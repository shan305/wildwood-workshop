#include "test.hpp"

using namespace wildwood;

namespace {

void reject(const test::Fixture& fixture, std::string_view expected) {
    std::string error;
    CHECK(!loadContent(fixture.world, fixture.questions, error));
    if (error.find(expected) == std::string::npos) {
        throw std::runtime_error("Expected " + std::string(expected) + ", got " + error);
    }
}

void production(const test::Fixture& fixture) {
    const auto content = fixture.content();
    CHECK(content.id == "fernlight-1");
    CHECK(content.name == "Fernlight Glade");
    CHECK(content.animals.size() == 3);
    CHECK(content.objects.size() == 11);
    CHECK(content.barriers.size() == 6);
    CHECK(content.quests.size() == 3);
    CHECK(content.questions.size() == 3);
    CHECK(content.animal("fox")->name == "Fenn");
    CHECK(content.animal("rabbit")->speed > content.animal("turtle")->speed);
    CHECK(content.object("cedar")->kind == ObjectKind::sample);
    CHECK(content.object("water")->kind == ObjectKind::station);
    CHECK(content.object("stone")->kind == ObjectKind::landmark);
    CHECK(content.object("welcome")->kind == ObjectKind::sign);
    CHECK(content.stationQuest("bridge-post")->id == "bridge");
    CHECK(content.stationQuest("tracks")->prerequisite == "bridge");
    CHECK(content.quest("bridge")->samples.size() == 3);
    CHECK(content.question("planks")->answers[1] == "12 boards");
    CHECK(content.question("vapor")->correct == 0);
    CHECK(content.question("webbed")->correct == 2);
    CHECK(!content.animal("unknown"));
    CHECK(!content.object("unknown"));
    CHECK(!content.stationQuest("cedar"));
    CHECK(!content.quest("unknown"));
    CHECK(!content.question("unknown"));
}

void lineEndings(const test::Fixture& fixture) {
    auto convert = [](const std::string& source) {
        std::string transformed;
        for (char ch : source) {
            if (ch == '\n') {
                transformed += '\r';
            }
            transformed += ch;
        }
        return transformed;
    };
    std::string error = "stale";
    const auto parsed = loadContent(
        "# Extra heading\r\n\r\n" + convert(fixture.world),
        convert(fixture.questions) + "# Last line has no newline",
        error
    );
    CHECK(parsed);
    CHECK(error.empty());
    CHECK(parsed->quests.size() == fixture.content().quests.size());
}

void extendsQuestions(const test::Fixture& fixture) {
    const auto world = test::replace(fixture.world, "|water|vapor|", "|water|rain|");
    const auto questions = fixture.questions +
        "question|rain|Science|What falls from a cloud?|Rain|Sand|Leaves|0|Think of weather.|Rain is liquid water.\n";
    const test::Fixture changed{world, questions};
    const auto content = changed.content();
    CHECK(content.questions.size() == 4);
    CHECK(content.quest("pond")->question == "rain");
    CHECK(content.question("rain")->prompt == "What falls from a cloud?");
}

void malformedRows(const test::Fixture& fixture) {
    reject({"", fixture.questions}, "Missing world record");
    reject({fixture.world + "alien|fenn\n", fixture.questions}, "Unknown record type");
    reject({fixture.world + "object|only-id\n", fixture.questions}, "Expected 8 fields");
    reject({fixture.world + "object|UPPER|sign|Label|0|7|1|Text\n", fixture.questions}, "Invalid record ID");
    reject({fixture.world + "object|extra|sign|  |0|7|1|Text\n", fixture.questions}, "required text");
    reject({fixture.world + "object|extra|sign|Label|0|7|1|Te\tst\n", fixture.questions}, "Control character");
    reject({fixture.world + "object|extra|portal|Label|0|7|1|Text\n", fixture.questions}, "Unknown object kind");
    reject({fixture.world + "world|next|Next|-9|-9|9|9|0|0\n", fixture.questions}, "Only one world");
}

void duplicateIds(const test::Fixture& fixture) {
    reject({fixture.world + "animal|fox|Other|Fox|A fox.|abcdef|6\n", fixture.questions}, "Duplicate ID: fox");
    reject({fixture.world + "object|cedar|sign|Other|-7|7|1|Text\n", fixture.questions}, "Duplicate ID: cedar");
    reject({fixture.world + "barrier|fern-pond|1|2|3|4|\n", fixture.questions}, "Duplicate ID: fern-pond");
    reject({fixture.world + "quest|bridge|Again|tracks|webbed|||Reward\n", fixture.questions}, "Duplicate ID: bridge");
    reject({fixture.world, fixture.questions + "question|vapor|Water|Prompt|A|B|C|2|Clue|Explanation\n"},
           "Duplicate ID: vapor");
}

void numbers(const test::Fixture& fixture) {
    for (const auto* value : {"NaN", "1e1", "12m", "+12", " 12"}) {
        const auto world = test::replace(fixture.world, "|0|12\n", std::string("|0|") + value + "\n");
        reject({world, fixture.questions}, "Expected a decimal number");
    }
    for (const auto* value : {"12.2.3", "20000", "-", "."}) {
        const auto world = test::replace(fixture.world, "|0|12\n", std::string("|0|") + value + "\n");
        reject({world, fixture.questions}, "Invalid");
    }
    reject({test::replace(fixture.world, "|d86a37|6", "|orange|6"), fixture.questions}, "hexadecimal color");
    reject({test::replace(fixture.world, "|d86a37|6", "|d86a37|0"), fixture.questions}, "Animal speed");
    reject({test::replace(fixture.world, "|d86a37|6", "|d86a37|16"), fixture.questions}, "Animal speed");
    reject({test::replace(fixture.world, "|0|9|2.2|", "|0|9|0.2|"), fixture.questions}, "Interaction reach");
    reject({test::replace(fixture.world, "|0|9|2.2|", "|0|9|6|"), fixture.questions}, "Interaction reach");
}

void geometry(const test::Fixture& fixture) {
    reject({test::replace(fixture.world, "|-21|-17|21|17|", "|21|-17|-21|17|"), fixture.questions}, "inverted");
    reject({test::replace(fixture.world, "|-21|-17|21|17|", "|-21|17|21|17|"), fixture.questions}, "empty edges");
    reject({test::replace(fixture.world, "|0|12\n", "|0|17\n"), fixture.questions}, "Spawn is outside");
    reject({test::replace(fixture.world, "|0|12\n", "|0|-1\n"), fixture.questions}, "Spawn intersects");
    reject({test::replace(fixture.world, "|-14|5|-9|10|", "|-23|5|-9|10|"), fixture.questions}, "Barrier outside");
    reject({test::replace(fixture.world, "|0|9|2.2|", "|0|18|2.2|"), fixture.questions}, "Object outside");
    reject({test::replace(fixture.world, "|0|9|2.2|", "|0|-1|2.2|"), fixture.questions}, "Object intersects");
    const Rectangle box{-3, -5, 3, 5};
    CHECK(box.contains({-3, -5}));
    CHECK(!box.contains({-3, -5}, 0.01));
    CHECK(box.contains({-3.2, -5}, -0.3));
}

void references(const test::Fixture& fixture) {
    reject({test::replace(fixture.world, "|2|0|bridge", "|2|0|missing"), fixture.questions}, "Unknown barrier quest");
    reject({test::replace(fixture.world, "|water|vapor|", "|water|mist|"), fixture.questions}, "Unknown question");
    reject({test::replace(fixture.world, "|tracks|webbed||bridge|", "|tracks|webbed||missing|"), fixture.questions},
           "Unknown prerequisite");
    reject({test::replace(fixture.world, "|tracks|webbed||bridge|", "|tracks|webbed||tracks|"), fixture.questions},
           "Quest prerequisite cycle");
    reject({test::replace(fixture.world, "|cedar,willow,maple||", "|cedar,willow,maple|tracks|"), fixture.questions},
           "Quest prerequisite cycle");
    reject({test::replace(fixture.world, "|cedar,willow,maple||", "|cedar,willow,cedar||"), fixture.questions},
           "Repeated quest sample");
    reject({test::replace(fixture.world, "|cedar,willow,maple||", "|cedar,willow,water||"), fixture.questions},
           "Invalid sample");
    reject({test::replace(fixture.world, "|cedar,willow,maple||", "|cedar,,maple||"), fixture.questions},
           "Invalid sample");
    reject({fixture.world + "quest|extra|Extra|tracks|webbed|||Reward\n", fixture.questions}, "multiple quests");
    reject({fixture.world + "quest|extra|Extra|cedar|webbed|||Reward\n", fixture.questions}, "Invalid quest station");
    reject({fixture.world + "object|extra|station|Outpost|3|7|1|Text\n", fixture.questions}, "Station has no quest");
}

void badQuestions(const test::Fixture& fixture) {
    reject({fixture.world, ""}, "Unknown question");
    reject({fixture.world, test::replace(fixture.questions, "|1|Count", "|3|Count")}, "index from 0 to 2");
    reject({fixture.world, test::replace(fixture.questions, "|1|Count", "|01|Count")}, "index from 0 to 2");
    reject({fixture.world, test::replace(fixture.questions, "|12 boards|", "|7 boards|")}, "must be distinct");
    reject({fixture.world, test::replace(fixture.questions, "|12 boards|", "||")}, "required text");
    reject({fixture.world, fixture.questions + "other|extra|Topic|Prompt|A|B|C|0|Hint|Note\n"},
           "Expected a question record");
    reject({fixture.world, fixture.questions + "question|extra\n"}, "questions:5");
}

void limits(const test::Fixture& fixture) {
    reject({std::string(128 * 1024 + 1, ' '), fixture.questions}, "world is too large");
    reject({fixture.world, std::string(128 * 1024 + 1, ' ' )}, "questions is too large");
    std::string questions = fixture.questions;
    for (int index = 0; index < 254; ++index) {
        questions += "question|extra-" + std::to_string(index) + "|Topic|Prompt|A|B|C|0|Hint|Note\n";
    }
    reject({fixture.world, questions}, "Too many records");
}

} // namespace

int main(int argc, char** argv) {
    return test::run(argc, argv, {
        {"production content and lookups", production},
        {"CRLF, blank lines and comments", lineEndings},
        {"question bank can grow independently", extendsQuestions},
        {"malformed records", malformedRows},
        {"duplicate IDs", duplicateIds},
        {"number, color and range validation", numbers},
        {"world and object geometry", geometry},
        {"cross-references and prerequisite cycles", references},
        {"question validation", badQuestions},
        {"content size and record limits", limits},
    });
}
