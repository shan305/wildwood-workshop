#include "wildwood/wire.hpp"

#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>

namespace wildwood {
namespace {

class Json {
public:
    Json() {
        stream_.imbue(std::locale::classic());
        stream_ << std::setprecision(std::numeric_limits<double>::max_digits10);
    }

    void string(std::string_view value) {
        constexpr char hex[] = "0123456789abcdef";
        raw("\"");
        for (const unsigned char ch : value) {
            if (ch == '"' || ch == '\\') {
                stream_ << '\\' << static_cast<char>(ch);
            } else if (ch < 32) {
                stream_ << "\\u00" << hex[ch >> 4] << hex[ch & 15];
            } else {
                stream_ << static_cast<char>(ch);
            }
        }
        raw("\"");
    }

    void raw(std::string_view value) { stream_ << value; }
    void number(double value) { stream_ << value; }

    void textField(std::string_view key, std::string_view value) {
        field(key);
        string(value);
    }

    void field(std::string_view key) {
        string(key);
        raw(":");
    }

    template<class Range, class Write>
    void array(const Range& range, Write write) {
        raw("[");
        bool first = true;
        for (const auto& entry : range) {
            if (!first) {
                raw(",");
            }
            write(entry);
            first = false;
        }
        raw("]");
    }

    void point(Point point) {
        raw("[");
        number(point.x);
        raw(",");
        number(point.z);
        raw("]");
    }

    void rectangle(const Rectangle& area) {
        array(std::array{area.left, area.near, area.right, area.far},
              [&](double value) { number(value); });
    }

    std::string str() const { return stream_.str(); }

private:
    std::ostringstream stream_;
};

} // namespace

std::string describeWorld(const Content& content) {
    Json json;
    json.raw("{");
    json.textField("id", content.id);
    json.raw(",");
    json.textField("name", content.name);
    json.raw(",\"bounds\":");
    json.rectangle(content.bounds);
    json.raw(",\"spawn\":");
    json.point(content.spawn);
    json.raw(",\"animals\":");
    json.array(content.animals, [&](const Animal& animal) {
        json.raw("{");
        json.textField("id", animal.id);
        json.raw(",");
        json.textField("name", animal.name);
        json.raw(",");
        json.textField("species", animal.species);
        json.raw(",");
        json.textField("description", animal.description);
        json.raw(",");
        json.textField("color", animal.color);
        json.raw("}");
    });
    json.raw(",\"objects\":");
    json.array(content.objects, [&](const Object& object) {
        json.raw("{");
        json.textField("id", object.id);
        json.raw(",");
        json.textField("kind", objectKindName(object.kind));
        json.raw(",");
        json.textField("name", object.name);
        json.raw(",\"position\":");
        json.point(object.position);
        json.raw(",");
        json.textField("text", object.text);
        json.raw("}");
    });
    json.raw(",\"barriers\":");
    json.array(content.barriers, [&](const Barrier& barrier) {
        json.raw("{");
        json.textField("id", barrier.id);
        json.raw(",\"area\":");
        json.rectangle(barrier.area);
        json.raw(",\"gate\":");
        json.raw(barrier.requiredQuest.empty() ? "false" : "true");
        json.raw("}");
    });
    json.raw("}");
    return json.str();
}

std::string describeFrame(const Game& game) {
    Json json;
    json.raw("{\"position\":");
    json.point(game.progress().position);
    json.raw(",\"facing\":");
    json.number(game.progress().facing);
    json.raw(",");
    const auto* nearby = game.nearby();
    json.textField("nearby", nearby ? nearby->id : "");
    json.raw("}");
    return json.str();
}

std::string describeState(const Game& game) {
    Json json;
    const auto& content = game.content();
    json.raw("{");
    json.textField("animal", game.progress().animal);
    json.raw(",\"finished\":");
    json.raw(game.finished() ? "true" : "false");
    json.raw(",\"samples\":");
    json.array(game.progress().samples, [&](const std::string& id) { json.string(id); });
    json.raw(",\"discovered\":");
    json.array(game.progress().discovered, [&](const std::string& id) { json.string(id); });
    json.raw(",\"open\":[");
    bool first = true;
    for (const auto& barrier : content.barriers) {
        if (game.open(barrier)) {
            if (!first) {
                json.raw(",");
            }
            json.string(barrier.id);
            first = false;
        }
    }
    json.raw("],\"quests\":");
    json.array(content.quests, [&](const Quest& quest) {
        json.raw("{");
        json.textField("id", quest.id);
        json.raw(",");
        json.textField("name", quest.name);
        json.raw(",");
        json.textField("stage", stageName(game.stage(quest)));
        json.raw(",\"collected\":");
        json.number(static_cast<double>(game.collected(quest)));
        json.raw(",\"needed\":");
        json.number(static_cast<double>(quest.samples.size()));
        json.raw(",");
        json.textField("station", quest.station);
        json.raw(",");
        json.textField("reward", quest.reward);
        json.raw("}");
    });
    json.raw(",\"notice\":{");
    json.textField("title", game.notice().title);
    json.raw(",");
    json.textField("text", game.notice().text);
    json.raw("},\"challenge\":");
    if (const auto* quest = content.quest(game.activeQuest())) {
        const auto& question = *content.question(quest->question);
        json.raw("{");
        json.textField("id", quest->id);
        json.raw(",");
        json.textField("topic", question.topic);
        json.raw(",");
        json.textField("prompt", question.prompt);
        json.raw(",\"choices\":");
        json.array(question.answers, [&](const std::string& answer) { json.string(answer); });
        json.raw("}");
    } else {
        json.raw("null");
    }
    json.raw("}");
    return json.str();
}

} // namespace wildwood
