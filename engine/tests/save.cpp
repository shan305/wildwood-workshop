#include "test.hpp"

using namespace wildwood;

namespace {

void rejectUnchanged(Game& game, std::string_view data, std::string_view expected) {
    const auto before = game.save();
    const std::string active(game.activeQuest());
    const auto notice = game.notice();
    std::string error;
    CHECK(!game.restore(data, error));
    if (error.find(expected) == std::string::npos) {
        throw std::runtime_error("Expected " + std::string(expected) + ", got " + error);
    }
    CHECK(game.save() == before);
    CHECK(game.activeQuest() == active);
    CHECK(game.notice().title == notice.title);
    CHECK(game.notice().text == notice.text);
}

void freshSave(const test::Fixture& fixture) {
    auto empty = fixture.game();
    auto original = fixture.game("fox");
    const auto source = original.save();
    CHECK(source ==
        "WILDWOOD 1\n"
        "world fernlight-1\n"
        "animal fox\n"
        "position 0 12 0\n"
        "samples 0\n"
        "completed 0\n"
        "discovered 0\n");
    std::string error = "stale";
    CHECK(empty.restore(source, error));
    CHECK(error.empty());
    CHECK(empty.started());
    CHECK(empty.progress().animal == "fox");
    CHECK(empty.save() == source);
    CHECK(!empty.finished());
}

void partialSave(const test::Fixture& fixture) {
    auto original = fixture.game("rabbit");
    test::go(original, -7, 8);
    test::use(original, "cedar");
    CHECK(original.move(0.33, 0.31, 0.045));
    const auto source = original.save();
    auto restored = fixture.game();
    std::string error;
    CHECK(restored.restore(source, error));
    CHECK(restored.save() == source);
    CHECK(restored.progress().animal == "rabbit");
    CHECK(restored.progress().position.x == original.progress().position.x);
    CHECK(restored.progress().position.z == original.progress().position.z);
    CHECK(restored.progress().facing == original.progress().facing);
    CHECK(restored.progress().samples.contains("cedar"));
    CHECK(restored.progress().discovered.contains("cedar"));
    CHECK(restored.progress().completed.empty());
    CHECK(restored.collected(*restored.content().quest("bridge")) == 1);
    CHECK(restored.stage(*restored.content().quest("bridge")) == QuestStage::collecting);
    CHECK(!restored.open(restored.content().barriers[2]));
    CHECK(restored.notice().title.empty());
    test::use(restored, "cedar");
    CHECK(restored.notice().title.find("already collected") != std::string::npos);
}

void crossingSave(const test::Fixture& fixture) {
    auto original = fixture.game("turtle");
    test::bridge(original);
    test::go(original, 0, -1);
    const auto source = original.save();
    auto restored = fixture.game("fox");
    std::string error;
    CHECK(restored.restore(source, error));
    CHECK(restored.save() == source);
    CHECK(!restored.select("rabbit"));
    CHECK(restored.progress().animal == "turtle");
    CHECK(restored.open(restored.content().barriers[2]));
    CHECK(restored.stage(*restored.content().quest("bridge")) == QuestStage::complete);
    CHECK(restored.stage(*restored.content().quest("tracks")) == QuestStage::ready);
    test::go(restored, 0, -5);
    test::use(restored, "north-sign");
    CHECK(restored.progress().discovered.contains("north-sign"));
}

void challengeSave(const test::Fixture& fixture) {
    auto original = fixture.game("fox");
    test::bridge(original);
    test::go(original, 0, -5);
    test::go(original, -8, -8);
    test::use(original, "tracks");
    CHECK(!original.answer(0));
    const auto source = original.save();
    std::string error;
    CHECK(original.restore(source, error));
    CHECK(original.activeQuest().empty());
    CHECK(original.notice().text.empty());
    CHECK(original.progress().discovered.contains("tracks"));
    CHECK(!original.progress().completed.contains("tracks"));
    CHECK(!original.answer(2));
    test::use(original, "tracks");
    CHECK(original.answer(2));
}

void saveHeaders(const test::Fixture& fixture) {
    auto game = fixture.game("fox");
    const auto source = game.save();
    rejectUnchanged(game, "", "unsupported format");
    rejectUnchanged(game, std::string(32 * 1024 + 1, 'a'), "too large");
    rejectUnchanged(game, test::replace(source, "WILDWOOD 1", "WILDWOOD 2"), "unsupported format");
    rejectUnchanged(game, test::replace(source, "fernlight-1", "fernlight-2"), "different world");
    rejectUnchanged(game, test::replace(source, "animal fox", "animal eel"), "saved animal");
    rejectUnchanged(game, test::replace(source, "animal fox", "character fox"), "saved animal");
    rejectUnchanged(game, source + "extra", "unexpected data");
}

void invalidCoordinates(const test::Fixture& fixture) {
    auto game = fixture.game("fox");
    const auto source = game.save();
    for (const auto* numbers : {"nan 12 0", "0 inf 0", "0 12 100", "0 12 -3.15", "0 12 x", "0"}) {
        rejectUnchanged(game, test::replace(source, "0 12 0", numbers), "position is invalid");
    }
    for (const auto* numbers : {"21 12 0", "0 -17 0", "0 -1 0", "-11 7 0", "99 12 0"}) {
        rejectUnchanged(game, test::replace(source, "0 12 0", numbers), "position is blocked");
    }
}

void invalidSets(const test::Fixture& fixture) {
    auto game = fixture.game("fox");
    const auto source = game.save();
    for (const auto* samples : {"samples -1", "samples 12", "samples 1 welcome",
                                "samples 1 mystery", "samples 2 cedar cedar"}) {
        rejectUnchanged(game, test::replace(source, "samples 0", samples), "samples are invalid");
    }
    for (const auto* completed : {"completed 4", "completed 1 mystery", "completed 2 bridge bridge"}) {
        rejectUnchanged(game, test::replace(source, "completed 0", completed), "quests are invalid");
    }
    for (const auto* discovered : {"discovered 100", "discovered 1 mystery", "discovered 2 water water"}) {
        rejectUnchanged(game, test::replace(source, "discovered 0", discovered), "discoveries are invalid");
    }
}

void impossibleProgress(const test::Fixture& fixture) {
    auto game = fixture.game("fox");
    const auto source = game.save();
    rejectUnchanged(game, test::replace(source, "samples 0", "samples 1 cedar"), "missing from the journal");
    rejectUnchanged(game, test::replace(source, "discovered 0", "discovered 1 cedar"), "missing from the collection");

    const auto forged = test::replace(source, "completed 0", "completed 1 bridge");
    rejectUnchanged(game, forged, "missing a prerequisite or discovery");
    rejectUnchanged(game, test::replace(forged, "discovered 0", "discovered 1 bridge-post"),
                    "missing a required sample");

    const auto dangling = test::replace(source, "completed 0", "completed 1 tracks");
    rejectUnchanged(game, test::replace(dangling, "discovered 0", "discovered 1 tracks"),
                    "missing a prerequisite or discovery");
}

void deterministicCollectionOrder(const test::Fixture& fixture) {
    auto first = fixture.game("fox");
    auto second = fixture.game("fox");
    test::go(first, -7, 8);
    test::use(first, "cedar");
    test::go(first, 6, 5);
    test::use(first, "willow");
    test::go(second, 6, 5);
    test::use(second, "willow");
    test::go(second, -7, 8);
    test::use(second, "cedar");
    CHECK(first.progress().samples == second.progress().samples);
    CHECK(first.progress().discovered == second.progress().discovered);

    const auto fromProgress = [](const Game& game) {
        const auto saved = game.save();
        return saved.substr(saved.find("samples "));
    };
    const auto canonical = fromProgress(first);
    CHECK(canonical == fromProgress(second));
    CHECK(canonical.starts_with("samples 2 cedar willow"));
    const auto saved = first.save();
    const auto shuffled = test::replace(saved, "samples 2 cedar willow", "samples 2 willow cedar");
    std::string error;
    CHECK(second.restore(shuffled, error));
    CHECK(second.save() == saved);
}

void incompatibleContentIdentities(const test::Fixture& fixture) {
    auto original = fixture.game("fox");
    test::bridge(original);
    const auto saved = original.save();
    const test::Fixture renamed{
        test::replace(fixture.world, "Fernlight Glade", "Fernlight Glade in Spring"),
        test::replace(fixture.questions, "Think of an animal", "Picture an animal")
    };
    auto sameWorld = renamed.game();
    std::string error;
    CHECK(sameWorld.restore(saved, error));
    CHECK(sameWorld.save() == saved);
    CHECK(sameWorld.open(sameWorld.content().barriers[2]));
    CHECK(sameWorld.content().name == "Fernlight Glade in Spring");

    const test::Fixture nextVersion{
        test::replace(fixture.world, "fernlight-1", "fernlight-2"), fixture.questions
    };
    auto newWorld = nextVersion.game("rabbit");
    rejectUnchanged(newWorld, saved, "different world");
    CHECK(newWorld.progress().animal == "rabbit");
}

void exitsOnlyAfterLastField(const test::Fixture& fixture) {
    auto game = fixture.game("fox");
    const auto saved = game.save();
    std::string error;
    CHECK(game.restore(saved + " \t\n", error));
    CHECK(game.save() == saved);
    rejectUnchanged(game, saved.substr(0, saved.find("discovered")), "discoveries are invalid");
    const auto afterNull = saved + std::string(1, '\0') + "another token";
    rejectUnchanged(game, afterNull, "unexpected data");
}

void atomicWhilePromptOpen(const test::Fixture& fixture) {
    auto game = fixture.game("fox");
    test::bridge(game);
    test::go(game, 0, -5);
    test::go(game, 6, -11);
    test::use(game, "water");
    CHECK(game.activeQuest() == "pond");
    CHECK(!game.answer(2));
    const auto source = game.save();
    rejectUnchanged(game, source + "garbage", "unexpected data");
    CHECK(game.activeQuest() == "pond");
    CHECK(game.answer(0));
}

} // namespace

int main(int argc, char** argv) {
    return test::run(argc, argv, {
        {"version one save format and fresh restore", freshSave},
        {"partial save retains full-precision pose and journal", partialSave},
        {"restore on an open gate", crossingSave},
        {"open challenge can be reopened after restore", challengeSave},
        {"invalid or incompatible save headers", saveHeaders},
        {"invalid and blocked coordinates", invalidCoordinates},
        {"unknown, repeated or oversized state sets", invalidSets},
        {"impossible quest and discovery progress", impossibleProgress},
        {"canonical save ordering after alternate collection routes", deterministicCollectionOrder},
        {"save compatibility follows world identity", incompatibleContentIdentities},
        {"save parsing handles missing and trailing data", exitsOnlyAfterLastField},
        {"rejected restore preserves active challenge", atomicWhilePromptOpen},
    });
}
