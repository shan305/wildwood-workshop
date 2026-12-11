#include "test.hpp"
#include "wildwood/audit.hpp"

using namespace wildwood;

namespace {

void production(const test::Fixture& fixture) {
    const auto report = auditContent(fixture.content());
    const std::vector<std::string> expected{"bridge", "tracks", "pond"};
    CHECK(report.progression == expected);
    CHECK(report.unreachableQuests.empty());
    CHECK(report.unreachableObjects.empty());
}

void solidCreek(const test::Fixture& fixture) {
    auto content = fixture.content();
    content.barriers[2].requiredQuest.clear();
    const auto report = auditContent(content);
    const std::vector<std::string> reachable{"bridge"};
    const std::vector<std::string> missed{"tracks", "pond"};
    CHECK(report.progression == reachable);
    CHECK(report.unreachableQuests == missed);
    CHECK(report.unreachableObjects.size() == 5);
}

void requirementBeyondOwnGate(const test::Fixture& fixture) {
    auto content = fixture.content();
    for (auto& object : content.objects) {
        if (object.id == "cedar") {
            object.position = {-3, -5};
        }
    }
    const auto report = auditContent(content);
    CHECK(report.progression.empty());
    CHECK(report.unreachableQuests.size() == 3);
    CHECK(report.unreachableObjects.front() == "cedar");
}

Content testLayout(double gap, double reach) {
    Content content;
    content.bounds = {-5, -5, 5, 5};
    content.spawn = {0, 3};
    content.barriers = {
        {"west", {-5, -0.5, -gap / 2, 0.5}, ""},
        {"east", {gap / 2, -0.5, 5, 0.5}, ""}
    };
    content.objects = {{"station", ObjectKind::station, "Station", {0, -2}, reach, "Text"}};
    content.quests = {{"first", "First", "station", "question", {}, "", "Reward"}};
    return content;
}

void playerClearance(const test::Fixture&) {
    CHECK(auditContent(testLayout(0.73, 0.5)).progression.size() == 1);
    CHECK(auditContent(testLayout(0.72, 0.5)).progression.empty());
    CHECK(auditContent(testLayout(0.71, 0.5)).progression.empty());
}

void reachAcrossObstacle(const test::Fixture&) {
    auto content = testLayout(0.6, 3.0);
    auto report = auditContent(content);
    CHECK(report.progression.size() == 1);
    CHECK(report.unreachableObjects.empty());
    content.objects[0].reach = 2.8;
    report = auditContent(content);
    CHECK(report.progression.empty());
    CHECK(report.unreachableObjects.size() == 1);
}

void overlappingWalls(const test::Fixture&) {
    auto content = testLayout(0.9, 0.5);
    content.barriers.push_back({"plug", {-0.7, -0.25, 0.7, 1.25}, ""});
    CHECK(auditContent(content).progression.empty());
    content.barriers.back().area = {-0.7, -0.25, -0.6, 1.25};
    CHECK(auditContent(content).progression.size() == 1);
}

void opensMultipleBarriers(const test::Fixture&) {
    auto content = testLayout(0.6, 0.5);
    content.barriers[0].requiredQuest = "key";
    content.barriers[1].requiredQuest = "key";
    content.objects.push_back({"key-post", ObjectKind::station, "Key", {0, 2}, 1, "Text"});
    content.quests.push_back({"key", "Key", "key-post", "question", {}, "", "Reward"});
    const auto report = auditContent(content);
    const std::vector<std::string> order{"key", "first"};
    CHECK(report.progression == order);
    CHECK(report.unreachableObjects.empty());
}

void unreachableOptionalDiscovery(const test::Fixture& fixture) {
    auto content = fixture.content();
    content.objects.push_back({"lost", ObjectKind::landmark, "Hidden", {0, 15}, 1, "Text"});
    content.barriers.push_back({"back", {-21, 13, 21, 14}, ""});
    const auto report = auditContent(content);
    CHECK(report.progression.size() == 3);
    CHECK(report.unreachableQuests.empty());
    CHECK(report.unreachableObjects.size() == 1);
    CHECK(report.unreachableObjects.front() == "lost");
}

} // namespace

int main(int argc, char** argv) {
    return test::run(argc, argv, {
        {"shipped world is reachable", production},
        {"solid creek separates the north bank", solidCreek},
        {"sample locked behind its own quest gate", requirementBeyondOwnGate},
        {"narrow corridor respects player clearance", playerClearance},
        {"interaction can reach beyond a barrier", reachAcrossObstacle},
        {"overlapping barriers cannot be crossed diagonally", overlappingWalls},
        {"a completed quest can open multiple barriers", opensMultipleBarriers},
        {"optional unreachable landmark is reported independently", unreachableOptionalDiscovery},
    });
}
