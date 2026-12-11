#include "wildwood/content.hpp"

#include <algorithm>
#include <cmath>
#include <locale>
#include <set>
#include <sstream>
#include <stdexcept>

namespace wildwood {
namespace {

using Fields = std::vector<std::string>;
constexpr std::size_t maxSourceSize = 128 * 1024;
constexpr std::size_t maxRows = 256;

Fields split(std::string_view text, char separator) {
    Fields fields;
    for (;;) {
        const auto end = text.find(separator);
        fields.emplace_back(text.substr(0, end));
        if (end == std::string_view::npos) {
            return fields;
        }
        text.remove_prefix(end + 1);
    }
}

[[noreturn]] void fail(const std::string& message) {
    throw std::runtime_error(message);
}

void require(bool condition, const std::string& message) {
    if (!condition) {
        fail(message);
    }
}

bool identifier(std::string_view text) {
    return !text.empty() && text.size() <= 48 &&
        std::all_of(text.begin(), text.end(), [](char ch) {
            return (ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '-';
        });
}

void row(const Fields& fields, std::size_t size, std::initializer_list<std::size_t> required) {
    require(fields.size() == size, "Expected " + std::to_string(size) + " fields");
    require(identifier(fields[1]), "Invalid record ID");
    for (const auto index : required) {
        require(fields[index].find_first_not_of(' ') != std::string::npos,
                "A required text field is empty");
    }
}

double decimal(const std::string& field) {
    require(!field.empty() && field.find_first_not_of("-0123456789.") == std::string::npos,
            "Expected a decimal number");
    std::istringstream input(field);
    input.imbue(std::locale::classic());
    double number{};
    require(static_cast<bool>(input >> number) &&
            input.peek() == std::char_traits<char>::eof() &&
            std::isfinite(number) && std::abs(number) <= 10000,
            "Invalid or out-of-range decimal number");
    return number;
}

Rectangle rectangle(const Fields& fields, std::size_t start) {
    const Rectangle area{
        decimal(fields[start]), decimal(fields[start + 1]),
        decimal(fields[start + 2]), decimal(fields[start + 3])
    };
    require(area.left < area.right && area.near < area.far, "Rectangle has inverted or empty edges");
    return area;
}

ObjectKind parseKind(std::string_view name) {
    for (const auto kind : {ObjectKind::sample, ObjectKind::station, ObjectKind::sign,
                            ObjectKind::landmark}) {
        if (objectKindName(kind) == name) {
            return kind;
        }
    }
    fail("Unknown object kind");
}

template<class T>
const T* byId(const std::vector<T>& entries, std::string_view id) {
    const auto found = std::find_if(entries.begin(), entries.end(), [&](const T& entry) {
        return entry.id == id;
    });
    return found == entries.end() ? nullptr : &*found;
}

template<class T>
void insert(std::vector<T>& entries, T value) {
    require(!byId(entries, value.id), "Duplicate ID: " + value.id);
    entries.push_back(std::move(value));
}

template<class Callback>
void readRows(std::string_view source, std::string_view label, Callback consume) {
    require(source.size() <= maxSourceSize, std::string(label) + " is too large");
    std::size_t lineNumber{};
    std::size_t rows{};
    std::istringstream lines{std::string(source)};
    std::string line;
    while (std::getline(lines, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        if (line.empty() || line.front() == '#') {
            continue;
        }
        try {
            require(++rows <= maxRows, "Too many records");
            require(std::none_of(line.begin(), line.end(), [](unsigned char ch) {
                return ch < 32 || ch == 127;
            }), "Control character in record");
            consume(split(line, '|'));
        } catch (const std::exception& error) {
            fail(std::string(label) + ":" + std::to_string(lineNumber) + ": " + error.what());
        }
    }
}

void readWorld(Content& content, const Fields& fields) {
    const auto& kind = fields.front();
    if (kind == "world") {
        row(fields, 9, {2});
        require(content.id.empty(), "Only one world record is allowed");
        content.id = fields[1];
        content.name = fields[2];
        content.bounds = rectangle(fields, 3);
        content.spawn = {decimal(fields[7]), decimal(fields[8])};
    } else if (kind == "animal") {
        row(fields, 7, {2, 3, 4, 5});
        const auto& color = fields[5];
        require(color.size() == 6 &&
                color.find_first_not_of("0123456789abcdefABCDEF") == std::string::npos,
                "Expected a six-digit hexadecimal color");
        const double speed = decimal(fields[6]);
        require(speed >= 1 && speed <= 15, "Animal speed must be between 1 and 15");
        insert(content.animals, Animal{fields[1], fields[2], fields[3], fields[4], color, speed});
    } else if (kind == "barrier") {
        row(fields, 7, {});
        insert(content.barriers, Barrier{fields[1], rectangle(fields, 2), fields[6]});
    } else if (kind == "object") {
        row(fields, 8, {2, 3, 7});
        const double reach = decimal(fields[6]);
        require(reach >= 0.5 && reach <= 5, "Interaction reach must be between 0.5 and 5");
        insert(content.objects, Object{
            fields[1], parseKind(fields[2]), fields[3],
            {decimal(fields[4]), decimal(fields[5])}, reach, fields[7]
        });
    } else if (kind == "quest") {
        row(fields, 8, {2, 3, 4, 7});
        Fields samples = fields[5].empty() ? Fields{} : split(fields[5], ',');
        insert(content.quests, Quest{
            fields[1], fields[2], fields[3], fields[4],
            std::move(samples), fields[6], fields[7]
        });
    } else {
        fail("Unknown record type: " + kind);
    }
}

void readQuestion(Content& content, const Fields& fields) {
    row(fields, 10, {2, 3, 4, 5, 6, 7, 8, 9});
    require(fields[0] == "question", "Expected a question record");
    require(fields[7] == "0" || fields[7] == "1" || fields[7] == "2",
            "Correct answer must be an index from 0 to 2");
    require(fields[4] != fields[5] && fields[4] != fields[6] && fields[5] != fields[6],
            "Answer choices must be distinct");
    insert(content.questions, Question{
        fields[1], fields[2], fields[3], {fields[4], fields[5], fields[6]},
        fields[7][0] - '0', fields[8], fields[9]
    });
}

void validate(const Content& content) {
    require(!content.id.empty(), "Missing world record");
    require(!content.animals.empty(), "At least one animal is required");
    require(!content.quests.empty(), "At least one quest is required");
    require(content.bounds.contains(content.spawn, playerRadius), "Spawn is outside the world");

    for (const auto& barrier : content.barriers) {
        require(content.bounds.contains({barrier.area.left, barrier.area.near}) &&
                content.bounds.contains({barrier.area.right, barrier.area.far}),
                "Barrier outside world: " + barrier.id);
        require(!barrier.area.contains(content.spawn, -playerRadius),
                "Spawn intersects barrier: " + barrier.id);
        require(barrier.requiredQuest.empty() || content.quest(barrier.requiredQuest),
                "Unknown barrier quest: " + barrier.requiredQuest);
    }

    for (const auto& object : content.objects) {
        require(content.bounds.contains(object.position, playerRadius),
                "Object outside world: " + object.id);
        for (const auto& barrier : content.barriers) {
            require(!barrier.area.contains(object.position, -playerRadius),
                    "Object intersects barrier: " + object.id);
        }
        require(object.kind != ObjectKind::station || content.stationQuest(object.id),
                "Station has no quest: " + object.id);
    }

    std::set<std::string> stations;
    for (const auto& quest : content.quests) {
        const auto* station = content.object(quest.station);
        require(station && station->kind == ObjectKind::station, "Invalid quest station: " + quest.id);
        require(stations.insert(quest.station).second, "Station hosts multiple quests: " + quest.station);
        require(content.question(quest.question), "Unknown question: " + quest.question);
        std::set<std::string> samples;
        for (const auto& id : quest.samples) {
            const auto* sample = content.object(id);
            require(sample && sample->kind == ObjectKind::sample, "Invalid sample: " + id);
            require(samples.insert(id).second, "Repeated quest sample: " + id);
        }
        std::set<std::string> chain{quest.id};
        const auto* next = &quest;
        while (!next->prerequisite.empty()) {
            require(chain.insert(next->prerequisite).second, "Quest prerequisite cycle: " + quest.id);
            const auto prerequisite = next->prerequisite;
            next = content.quest(prerequisite);
            require(next, "Unknown prerequisite: " + prerequisite);
        }
    }
}

} // namespace

bool Rectangle::contains(Point point, double margin) const {
    return point.x >= left + margin && point.x <= right - margin &&
           point.z >= near + margin && point.z <= far - margin;
}

const Animal* Content::animal(std::string_view key) const { return byId(animals, key); }
const Object* Content::object(std::string_view key) const { return byId(objects, key); }
const Quest* Content::quest(std::string_view key) const { return byId(quests, key); }
const Question* Content::question(std::string_view key) const { return byId(questions, key); }

const Quest* Content::stationQuest(std::string_view key) const {
    const auto found = std::find_if(quests.begin(), quests.end(), [&](const Quest& quest) {
        return quest.station == key;
    });
    return found == quests.end() ? nullptr : &*found;
}

std::string_view objectKindName(ObjectKind kind) {
    switch (kind) {
    case ObjectKind::sample: return "sample";
    case ObjectKind::station: return "station";
    case ObjectKind::sign: return "sign";
    case ObjectKind::landmark: return "landmark";
    }
    return {};
}

std::optional<Content> loadContent(std::string_view world, std::string_view questions,
                                   std::string& error) {
    error.clear();
    Content content;
    try {
        readRows(world, "world", [&](const Fields& fields) { readWorld(content, fields); });
        readRows(questions, "questions", [&](const Fields& fields) { readQuestion(content, fields); });
        validate(content);
    } catch (const std::exception& failure) {
        error = failure.what();
        return std::nullopt;
    }
    return content;
}

} // namespace wildwood
