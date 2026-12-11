#include "test.hpp"

using namespace wildwood;

namespace {

void reachNorth(Game& game) {
    test::go(game, 0, -5);
    test::use(game, "north-sign");
    CHECK(game.progress().position.z < -2);
}

void tracks(Game& game) {
    test::go(game, 0, -5);
    test::go(game, -8, -8);
    test::use(game, "tracks");
    CHECK(game.activeQuest() == "tracks");
    CHECK(!game.answer(1));
    CHECK(!game.progress().completed.contains("tracks"));
    CHECK(game.answer(2));
    CHECK(game.progress().completed.contains("tracks"));
}

void pond(Game& game) {
    test::go(game, 0, -5);
    test::go(game, 6, -11);
    test::use(game, "water");
    CHECK(game.activeQuest() == "pond");
    CHECK(!game.answer(2));
    CHECK(!game.progress().completed.contains("pond"));
    CHECK(game.answer(0));
    CHECK(game.progress().completed.contains("pond"));
}

void allAnimals(const test::Fixture& fixture) {
    for (const auto* animal : {"fox", "rabbit", "turtle"}) {
        auto game = fixture.game(animal);
        test::bridge(game);
        reachNorth(game);
        tracks(game);
        CHECK(!game.finished());
        pond(game);
        CHECK(game.finished());
        CHECK(game.progress().completed.size() == 3);
        CHECK(game.progress().samples.size() == 3);
        const auto saved = game.save();
        std::string error;
        auto resumed = fixture.game();
        CHECK(resumed.restore(saved, error));
        CHECK(resumed.finished());
        CHECK(resumed.progress().animal == animal);
        CHECK(resumed.save() == saved);
        CHECK(resumed.move(0, 1, 0.1));
    }
}

void northQuestsCanBeReordered(const test::Fixture& fixture) {
    auto game = fixture.game("rabbit");
    test::bridge(game);
    reachNorth(game);
    pond(game);
    CHECK(game.stage(*game.content().quest("tracks")) == QuestStage::ready);
    CHECK(!game.finished());
    tracks(game);
    CHECK(game.finished());
    CHECK(game.open(game.content().barriers[2]));

    test::go(game, 0, -8);
    test::go(game, 0, -14);
    test::use(game, "lookout");
    CHECK(game.progress().discovered.contains("lookout"));
    test::go(game, 0, 2.2);
    test::use(game, "bridge-post");
    CHECK(game.activeQuest().empty());
    CHECK(game.finished());
}

void routeAfterRestore(const test::Fixture& fixture) {
    auto game = fixture.game("turtle");
    test::go(game, -7, 8);
    test::use(game, "cedar");
    const auto saved = game.save();

    auto resumed = fixture.game();
    std::string error;
    CHECK(resumed.restore(saved, error));
    test::go(resumed, -6, 2);
    test::use(resumed, "maple");
    test::go(resumed, 6, 5);
    test::use(resumed, "willow");
    test::go(resumed, 0, 2.2);
    test::use(resumed, "bridge-post");
    CHECK(resumed.answer(1));
    reachNorth(resumed);
    tracks(resumed);
    const auto northSave = resumed.save();
    CHECK(game.restore(northSave, error));
    CHECK(game.progress().completed.contains("tracks"));
    CHECK(game.progress().completed.contains("bridge"));
    CHECK(!game.finished());
    pond(game);
    CHECK(game.finished());
}

void editedQuestionDrivesAnswer(const test::Fixture& fixture) {
    const test::Fixture changed{
        fixture.world,
        test::replace(fixture.questions, "|Duck|2|Think", "|Duck|0|Think")
    };
    auto game = changed.game("fox");
    test::bridge(game);
    reachNorth(game);
    test::go(game, -8, -8);
    test::use(game, "tracks");
    CHECK(!game.answer(2));
    CHECK(game.answer(0));
    CHECK(game.stage(*game.content().quest("tracks")) == QuestStage::complete);
}

} // namespace

int main(int argc, char** argv) {
    return test::run(argc, argv, {
        {"full quest path and completed save with every animal", allAnimals},
        {"north-bank order and free exploration after completion", northQuestsCanBeReordered},
        {"resume between samples and between stations", routeAfterRestore},
        {"edited question data determines the answer", editedQuestionDrivesAnswer},
    });
}
