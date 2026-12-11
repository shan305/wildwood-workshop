#include "wildwood/game.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace wildwood {
namespace {

constexpr double maxFrameSeconds = 0.25;
constexpr double maxStep = 0.10;

double distanceSquared(Point a, Point b) {
    const double x = a.x - b.x;
    const double z = a.z - b.z;
    return x * x + z * z;
}

} // namespace

Game::Game(Content content) : content_(std::move(content)) {
    progress_.position = content_.spawn;
}

std::string_view stageName(QuestStage stage) {
    switch (stage) {
    case QuestStage::locked: return "locked";
    case QuestStage::collecting: return "collecting";
    case QuestStage::ready: return "ready";
    case QuestStage::complete: return "complete";
    }
    return {};
}

bool Game::select(std::string_view animal) {
    if (started() || !content_.animal(animal)) {
        return false;
    }
    progress_.animal = animal;
    return true;
}

bool Game::finished() const {
    return started() && progress_.completed.size() == content_.quests.size();
}

bool Game::open(const Barrier& barrier) const {
    return !barrier.requiredQuest.empty() && progress_.completed.contains(barrier.requiredQuest);
}

bool Game::walkable(Point point, const Progress& progress) const {
    if (!content_.bounds.contains(point, playerRadius)) {
        return false;
    }
    return std::none_of(content_.barriers.begin(), content_.barriers.end(), [&](const Barrier& barrier) {
        return !progress.completed.contains(barrier.requiredQuest) &&
               barrier.area.contains(point, -playerRadius);
    });
}

bool Game::move(double x, double z, double seconds) {
    if (!started() || !activeQuest_.empty() || !std::isfinite(x) || !std::isfinite(z) ||
        !std::isfinite(seconds) || seconds <= 0) {
        return false;
    }
    x = std::clamp(x, -1.0, 1.0);
    z = std::clamp(z, -1.0, 1.0);
    const auto magnitude = std::hypot(x, z);
    if (magnitude == 0) {
        return false;
    }
    const auto scale = content_.animal(progress_.animal)->speed *
                       std::min(seconds, maxFrameSeconds) / std::max(1.0, magnitude);
    const auto steps = std::max(1, static_cast<int>(std::ceil(magnitude * scale / maxStep)));
    const double dx = x * scale / steps;
    const double dz = z * scale / steps;
    progress_.facing = std::atan2(x, z);
    auto& position = progress_.position;
    const auto before = position;
    for (int step = 0; step < steps; ++step) {
        if (walkable({position.x + dx, position.z}, progress_)) {
            position.x += dx;
        }
        if (walkable({position.x, position.z + dz}, progress_)) {
            position.z += dz;
        }
    }
    return position.x != before.x || position.z != before.z;
}

const Object* Game::nearby() const {
    if (!started()) {
        return nullptr;
    }
    const Object* nearest = nullptr;
    double best = std::numeric_limits<double>::infinity();
    for (const auto& object : content_.objects) {
        const auto distance = distanceSquared(progress_.position, object.position);
        if (distance < best && distance <= object.reach * object.reach) {
            nearest = &object;
            best = distance;
        }
    }
    return nearest;
}

std::size_t Game::collected(const Quest& quest) const {
    return static_cast<std::size_t>(std::count_if(quest.samples.begin(), quest.samples.end(),
        [&](const std::string& sample) { return progress_.samples.contains(sample); }));
}

QuestStage Game::stage(const Quest& quest) const {
    if (progress_.completed.contains(quest.id)) {
        return QuestStage::complete;
    }
    if (!quest.prerequisite.empty() && !progress_.completed.contains(quest.prerequisite)) {
        return QuestStage::locked;
    }
    return collected(quest) == quest.samples.size() ? QuestStage::ready : QuestStage::collecting;
}

void Game::discover(const Object& object) {
    progress_.discovered.insert(object.id);
    notice_ = {object.name, object.text};
}

bool Game::interact() {
    const auto* object = nearby();
    if (!object || !activeQuest_.empty()) {
        return false;
    }
    discover(*object);
    switch (object->kind) {
    case ObjectKind::sample:
        if (progress_.samples.insert(object->id).second) {
            notice_.title = "Collected " + object->name;
        } else {
            notice_.title = object->name + " (already collected)";
        }
        return true;
    case ObjectKind::sign:
    case ObjectKind::landmark:
        return true;
    case ObjectKind::station:
        break;
    }

    const auto& quest = *content_.stationQuest(object->id);
    switch (stage(quest)) {
    case QuestStage::locked:
        notice_.text = "Finish " + content_.quest(quest.prerequisite)->name + " first.";
        break;
    case QuestStage::collecting:
        notice_.text = "Find the remaining bundles. You have " +
            std::to_string(collected(quest)) + " of " + std::to_string(quest.samples.size()) + ".";
        break;
    case QuestStage::ready:
        activeQuest_ = quest.id;
        break;
    case QuestStage::complete:
        notice_.text = quest.reward;
        break;
    }
    return true;
}

bool Game::answer(int choice) {
    if (activeQuest_.empty() || choice < 0 || choice > 2) {
        return false;
    }
    const auto& quest = *content_.quest(activeQuest_);
    const auto& question = *content_.question(quest.question);
    if (choice != question.correct) {
        notice_ = {"Try again", question.clue};
        return false;
    }
    progress_.completed.insert(quest.id);
    activeQuest_.clear();
    notice_ = {quest.reward, question.explanation};
    return true;
}

void Game::dismiss() {
    activeQuest_.clear();
    notice_ = {};
}

} // namespace wildwood
