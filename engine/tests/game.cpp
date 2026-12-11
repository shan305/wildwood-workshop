#include "test.hpp"

#include <limits>
#include <random>

using namespace wildwood;

namespace {

void selectAnimal(const test::Fixture& fixture) {
    auto game = fixture.game();
    CHECK(!game.started());
    CHECK(!game.finished());
    CHECK(!game.nearby());
    CHECK(!game.interact());
    CHECK(!game.move(1, 0, 0.1));
    CHECK(!game.answer(0));
    CHECK(game.save().empty());
    CHECK(!game.select(""));
    CHECK(!game.select("Fox"));
    CHECK(game.select("fox"));
    CHECK(game.started());
    CHECK(!game.select("rabbit"));
    CHECK(game.progress().animal == "fox");
    CHECK(game.progress().position.x == game.content().spawn.x);
    CHECK(game.progress().position.z == game.content().spawn.z);
}

void animalSpeeds(const test::Fixture& fixture) {
    for (const auto& animal : fixture.content().animals) {
        auto game = fixture.game(animal.id);
        CHECK(game.move(1, 0, 0.2));
        CHECK(test::near(game.progress().position.x, animal.speed * 0.2));
        CHECK(test::near(game.progress().position.z, game.content().spawn.z));
        CHECK(test::near(game.progress().facing, std::acos(-1.0) / 2));
        test::go(game, 0, 9);
        test::use(game, "welcome");
        CHECK(game.progress().discovered.contains("welcome"));
    }
}

void diagonalAndAnalog(const test::Fixture& fixture) {
    auto diagonal = fixture.game("fox");
    auto cardinal = fixture.game("fox");
    auto analog = fixture.game("fox");
    CHECK(diagonal.move(1, -1, 0.125));
    CHECK(cardinal.move(1, 0, 0.125));
    CHECK(analog.move(0.3, 0.4, 0.125));
    const auto point = diagonal.progress().position;
    const auto start = diagonal.content().spawn;
    CHECK(test::near(std::hypot(point.x - start.x, point.z - start.z), cardinal.progress().position.x));
    CHECK(test::near(analog.progress().position.x, 0.225));
    CHECK(test::near(analog.progress().position.z, 12.3));
    CHECK(test::near(diagonal.progress().facing, std::acos(-1.0) * 0.75));
}

void rejectsInvalidMovement(const test::Fixture& fixture) {
    auto game = fixture.game("turtle");
    const auto original = game.save();
    const auto nan = std::numeric_limits<double>::quiet_NaN();
    const auto inf = std::numeric_limits<double>::infinity();
    CHECK(!game.move(nan, 0, 0.1));
    CHECK(!game.move(0, nan, 0.1));
    CHECK(!game.move(1, inf, 0.1));
    CHECK(!game.move(1, 0, nan));
    CHECK(!game.move(1, 0, inf));
    CHECK(!game.move(1, 0, -1));
    CHECK(!game.move(1, 0, 0));
    CHECK(!game.move(0, 0, 0.125));
    CHECK(game.save() == original);
    CHECK(game.move(100, 0, 100));
    CHECK(test::near(game.progress().position.x, 5.4 * 0.25));
}

void bounds(const test::Fixture& fixture) {
    auto game = fixture.game("rabbit");
    for (int index = 0; index < 55; ++index) {
        game.move(1, 0, 0.25);
        game.move(0, 1, 0.25);
    }
    const auto point = game.progress().position;
    CHECK(point.x > 20.5);
    CHECK(point.x <= 21 - playerRadius);
    CHECK(point.z > 16.5);
    CHECK(point.z <= 17 - playerRadius);
    CHECK(game.move(-1, -1, 0.2));
}

void creekCollision(const test::Fixture& fixture) {
    auto game = fixture.game("rabbit");
    for (int index = 0; index < 32; ++index) {
        game.move(0, -1, 0.25);
    }
    CHECK(game.progress().position.z >= playerRadius);
    CHECK(game.progress().position.z < 0.48);
    CHECK(!game.open(game.content().barriers[2]));
    for (int index = 0; index < 12; ++index) {
        game.move(1, -1, 0.25);
    }
    CHECK(game.progress().position.x > 10);
    CHECK(game.progress().position.z >= playerRadius);
}

void landmarksAndSample(const test::Fixture& fixture) {
    auto game = fixture.game("turtle");
    test::go(game, 0, 9);
    test::use(game, "welcome");
    CHECK(game.notice().title == "Trailhead");
    CHECK(game.progress().samples.empty());
    test::go(game, -7, 8);
    test::use(game, "cedar");
    CHECK(game.notice().title == "Collected Cedar bundle");
    CHECK(game.progress().samples.size() == 1);
    CHECK(game.progress().discovered.size() == 2);
    test::use(game, "cedar");
    CHECK(game.notice().title.find("already collected") != std::string::npos);
    CHECK(game.progress().samples.size() == 1);
    CHECK(game.progress().discovered.size() == 2);
    test::go(game, -7, 3);
    test::go(game, -16, 3);
    test::use(game, "ferns");
    CHECK(game.notice().text.find("spores") != std::string::npos);
    CHECK(game.progress().discovered.contains("ferns"));
}

void nearestObject(const test::Fixture& fixture) {
    const test::Fixture withNeighbor{
        fixture.world + "object|neighbor|sign|Nearby|0|9.5|2.2|A second marker.\n", fixture.questions
    };
    auto game = withNeighbor.game("fox");
    CHECK(!game.nearby());
    test::go(game, 0, 9.8);
    CHECK(game.nearby()->id == "neighbor");
    test::go(game, 0, 8.8);
    CHECK(game.nearby()->id == "welcome");
    test::go(game, 0, 5.5);
    CHECK(!game.nearby());
}

void questTransitions(const test::Fixture& fixture) {
    auto game = fixture.game("fox");
    const auto& bridge = *game.content().quest("bridge");
    const auto& pond = *game.content().quest("pond");
    CHECK(game.stage(bridge) == QuestStage::collecting);
    CHECK(game.stage(pond) == QuestStage::locked);
    test::go(game, 0, 2.2);
    test::use(game, "bridge-post");
    CHECK(game.activeQuest().empty());
    CHECK(game.notice().text.find("0 of 3") != std::string::npos);
    test::go(game, -6, 2);
    test::use(game, "maple");
    CHECK(game.collected(bridge) == 1);
    test::go(game, -7, 8);
    test::use(game, "cedar");
    CHECK(game.collected(bridge) == 2);
    CHECK(game.stage(bridge) == QuestStage::collecting);
    test::go(game, 6, 5);
    test::use(game, "willow");
    CHECK(game.collected(bridge) == 3);
    CHECK(game.stage(bridge) == QuestStage::ready);
    CHECK(game.stage(pond) == QuestStage::locked);
    test::go(game, 0, 2.2);
    test::use(game, "bridge-post");
    CHECK(game.activeQuest() == "bridge");
    CHECK(!game.move(1, 0, 0.1));
    CHECK(!game.interact());
    CHECK(!game.answer(-1));
    CHECK(!game.answer(3));
    CHECK(!game.answer(0));
    CHECK(game.notice().title == "Try again");
    CHECK(game.notice().text == game.content().question("planks")->clue);
    CHECK(game.activeQuest() == "bridge");
    CHECK(!game.open(game.content().barriers[2]));
    game.dismiss();
    CHECK(game.activeQuest().empty());
    CHECK(game.notice().title.empty());
    CHECK(game.stage(bridge) == QuestStage::ready);
    test::use(game, "bridge-post");
    CHECK(game.answer(1));
    CHECK(game.activeQuest().empty());
    CHECK(game.notice().text == game.content().question("planks")->explanation);
    CHECK(game.stage(bridge) == QuestStage::complete);
    CHECK(game.stage(pond) == QuestStage::ready);
    CHECK(game.open(game.content().barriers[2]));
    CHECK(!game.open(game.content().barriers[0]));
    CHECK(!game.answer(1));
    test::use(game, "bridge-post");
    CHECK(game.activeQuest().empty());
    CHECK(game.notice().text == bridge.reward);
    CHECK(!game.finished());
}

void randomizedMovement(const test::Fixture& fixture) {
    // A stable linear congruential sequence produces the same inputs on every
    // standard library implementation. Each route tests before and after opening.
    std::minstd_rand generator(10307);
    for (const auto* animal : {"fox", "rabbit", "turtle"}) {
        auto game = fixture.game(animal);
        const auto travel = [&]() {
            for (int index = 0; index < 1500; ++index) {
                const auto axis = [&]() {
                    return static_cast<double>(generator() % 201) / 100.0 - 1.0;
                };
                const double x = axis();
                const double z = axis();
                const double time = static_cast<double>(generator() % 400) / 1000.0;
                const auto before = game.progress().position;
                const auto moved = game.move(x, z, time);
                const auto after = game.progress().position;
                const double distance = std::hypot(after.x - before.x, after.z - before.z);
                const double speed = game.content().animal(animal)->speed;
                CHECK(moved == (distance > 0));
                CHECK(distance <= speed * std::min(time, 0.25) + 1e-9);
                CHECK(game.content().bounds.contains(after, playerRadius));
                for (const auto& barrier : game.content().barriers) {
                    CHECK(game.open(barrier) || !barrier.area.contains(after, -playerRadius));
                }
                if (index % 100 == 0) {
                    auto replay = fixture.game();
                    std::string error;
                    CHECK(replay.restore(game.save(), error));
                    CHECK(replay.save() == game.save());
                    CHECK(replay.move(x, z, time) == game.move(x, z, time));
                    CHECK(replay.save() == game.save());
                }
            }
        };
        travel();
        game = fixture.game(animal);
        test::bridge(game);
        travel();
    }
}

void movementSubdivisions(const test::Fixture& fixture) {
    auto reference = fixture.game("fox");
    auto split = fixture.game("fox");
    CHECK(reference.move(0.4, -0.6, 0.2));
    for (int index = 0; index < 20; ++index) {
        CHECK(split.move(0.4, -0.6, 0.01));
    }
    CHECK(test::near(reference.progress().position.x, split.progress().position.x));
    CHECK(test::near(reference.progress().position.z, split.progress().position.z));
    CHECK(test::near(reference.progress().facing, split.progress().facing));
}

void lockedReachableStation(const test::Fixture& fixture) {
    const test::Fixture changed{
        test::replace(fixture.world, "|Tracks station|-8|-8|", "|Tracks station|4|10|"), fixture.questions
    };
    auto game = changed.game("fox");
    test::go(game, 4, 10);
    test::use(game, "tracks");
    CHECK(game.activeQuest().empty());
    CHECK(game.progress().discovered.contains("tracks"));
    CHECK(game.notice().text == "Finish Mend the bridge first.");
    CHECK(!game.answer(2));
}

} // namespace

int main(int argc, char** argv) {
    return test::run(argc, argv, {
        {"selection and commands before starting", selectAnimal},
        {"all three animals move and interact", animalSpeeds},
        {"diagonal and analog movement", diagonalAndAnalog},
        {"invalid movement and frame cap", rejectsInvalidMovement},
        {"world bounds", bounds},
        {"closed creek and wall sliding", creekCollision},
        {"sign, sample and landmark interactions", landmarksAndSample},
        {"nearest eligible object", nearestObject},
        {"quest lifecycle and gate transitions", questTransitions},
        {"locked station feedback", lockedReachableStation},
        {"seeded routes retain collision and deterministic saves", randomizedMovement},
        {"equal elapsed movement away from obstacles", movementSubdivisions},
    });
}
