#include "test.hpp"
#include "wildwood/wire.hpp"

#include <locale>

using namespace wildwood;

namespace {

bool has(std::string_view text, std::string_view piece) {
    return text.find(piece) != std::string_view::npos;
}

void worldView(const test::Fixture& fixture) {
    const auto world = describeWorld(fixture.content());
    CHECK(has(world, "\"id\":\"fernlight-1\""));
    CHECK(has(world, "\"name\":\"Fernlight Glade\""));
    CHECK(has(world, "\"bounds\":[-21,-17,21,17]"));
    CHECK(has(world, "\"spawn\":[0,12]"));
    CHECK(has(world, "\"id\":\"fox\",\"name\":\"Fenn\""));
    CHECK(has(world, "\"id\":\"rabbit\",\"name\":\"Pip\""));
    CHECK(has(world, "\"id\":\"turtle\",\"name\":\"Tansy\""));
    CHECK(has(world, "\"kind\":\"sample\",\"name\":\"Cedar bundle\""));
    CHECK(has(world, "\"kind\":\"station\",\"name\":\"Bridge workshop\""));
    CHECK(has(world, "\"kind\":\"landmark\",\"name\":\"Fernlight lookout\""));
    CHECK(has(world, "\"id\":\"bridge-gate\",\"area\":[-2,-2,2,0],\"gate\":true"));
    CHECK(has(world, "\"id\":\"north-pond\",\"area\":[7,-13,13,-8],\"gate\":false"));
    CHECK(!has(world, "12 boards"));
    CHECK(!has(world, "\"correct\""));
}

void strings(const test::Fixture& fixture) {
    auto content = fixture.content();
    content.name = "A \"quote\" and \\ path";
    content.objects.front().name = "New\nline\ttab";
    content.objects.front().text = "Caf\xc3\xa9";
    const auto world = describeWorld(content);
    CHECK(has(world, R"(A \"quote\" and \\ path)"));
    CHECK(has(world, R"(New\u000aline\u0009tab)"));
    CHECK(has(world, "Caf\xc3\xa9"));
    CHECK(!has(world, "\n"));
    CHECK(!has(world, "\t"));
}

void frames(const test::Fixture& fixture) {
    auto game = fixture.game();
    CHECK(describeFrame(game) == "{\"position\":[0,12],\"facing\":0,\"nearby\":\"\"}");
    CHECK(game.select("fox"));
    test::go(game, 0, 9.1);
    CHECK(has(describeFrame(game), "\"nearby\":\"welcome\""));
    CHECK(!has(describeFrame(game), "quests"));
    CHECK(!has(describeFrame(game), "animals"));
    test::go(game, 0, 6.3);
    CHECK(has(describeFrame(game), "\"nearby\":\"\""));
}

void statePayload(const test::Fixture& fixture) {
    auto game = fixture.game("fox");
    const auto start = describeState(game);
    CHECK(has(start, "\"animal\":\"fox\""));
    CHECK(has(start, "\"finished\":false"));
    CHECK(has(start, "\"samples\":[]"));
    CHECK(has(start, "\"discovered\":[]"));
    CHECK(has(start, "\"open\":[]"));
    CHECK(has(start, "\"stage\":\"collecting\",\"collected\":0,\"needed\":3"));
    CHECK(has(start, "\"stage\":\"locked\",\"collected\":0,\"needed\":0"));
    CHECK(has(start, "\"challenge\":null"));

    test::bridge(game);
    const auto bridge = describeState(game);
    CHECK(has(bridge, "\"samples\":[\"cedar\",\"maple\",\"willow\"]"));
    CHECK(has(bridge, "\"discovered\":[\"bridge-post\",\"cedar\",\"maple\",\"willow\"]"));
    CHECK(has(bridge, "\"open\":[\"bridge-gate\"]"));
    CHECK(has(bridge, "\"stage\":\"complete\",\"collected\":3,\"needed\":3"));
    CHECK(has(bridge, "\"stage\":\"ready\",\"collected\":0,\"needed\":0"));

    test::go(game, 0, -5);
    test::go(game, -8, -8);
    test::use(game, "tracks");
    const auto prompt = describeState(game);
    CHECK(has(prompt, "\"challenge\":{\"id\":\"tracks\",\"topic\":\"Animals\""));
    CHECK(has(prompt, "\"choices\":[\"Red fox\",\"Cottontail rabbit\",\"Duck\"]"));
    CHECK(!has(prompt, "\"correct\""));
    CHECK(!has(prompt, "Many ducks have webbed feet"));
    CHECK(!game.answer(0));
    CHECK(has(describeState(game), game.content().question("webbed")->clue));
    CHECK(game.answer(2));
    CHECK(has(describeState(game), game.content().question("webbed")->explanation));
}

struct CommaDecimal : std::numpunct<char> {
    char do_decimal_point() const override { return ','; }
};

void localeIndependentOutput(const test::Fixture& fixture) {
    auto game = fixture.game("fox");
    CHECK(game.move(1, 0, 0.125));
    struct RestoreLocale {
        std::locale previous;
        ~RestoreLocale() { std::locale::global(previous); }
    } guard{std::locale::global(std::locale(std::locale::classic(), new CommaDecimal))};

    const auto json = describeFrame(game);
    CHECK(has(json, "\"position\":[0.75,12]"));
    CHECK(has(game.save(), "position 0.75 12"));
    std::string error;
    CHECK(game.restore(game.save(), error));
}

} // namespace

int main(int argc, char** argv) {
    return test::run(argc, argv, {
        {"world geometry, objects and animals", worldView},
        {"JSON escaping and UTF-8 text", strings},
        {"short pose and proximity messages", frames},
        {"presentation data at each quest stage", statePayload},
        {"numeric output with a nondefault locale", localeIndependentOutput},
    });
}
