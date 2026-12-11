#include "wildwood/game.hpp"

#include <cmath>
#include <iomanip>
#include <limits>
#include <locale>
#include <sstream>

namespace wildwood {
namespace {

constexpr std::string_view signature = "WILDWOOD 1";
constexpr std::size_t maxSaveSize = 32 * 1024;

template<class Set>
void writeSet(std::ostream& stream, const char* label, const Set& ids) {
    stream << label << ' ' << ids.size();
    for (const auto& id : ids) {
        stream << ' ' << id;
    }
    stream << '\n';
}

template<class Set, class Predicate>
bool readSet(std::istream& stream, std::string_view label, std::size_t limit,
             Set& ids, Predicate valid) {
    std::string rowLabel;
    std::size_t count{};
    if (!(stream >> rowLabel >> count) || rowLabel != label || count > limit) {
        return false;
    }
    for (std::size_t index = 0; index < count; ++index) {
        std::string id;
        if (!(stream >> id) || !valid(id) || !ids.insert(id).second) {
            return false;
        }
    }
    return true;
}

} // namespace

std::string Game::save() const {
    if (!started()) {
        return {};
    }
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    stream << std::setprecision(std::numeric_limits<double>::max_digits10)
           << signature << '\n'
           << "world " << content_.id << '\n'
           << "animal " << progress_.animal << '\n'
           << "position " << progress_.position.x << ' ' << progress_.position.z
           << ' ' << progress_.facing << '\n';
    writeSet(stream, "samples", progress_.samples);
    writeSet(stream, "completed", progress_.completed);
    writeSet(stream, "discovered", progress_.discovered);
    return stream.str();
}

bool Game::restore(std::string_view source, std::string& error) {
    error.clear();
    const auto reject = [&](std::string message) {
        error = std::move(message);
        return false;
    };
    if (source.size() > maxSaveSize) {
        return reject("The save is too large.");
    }
    std::istringstream stream{std::string(source)};
    stream.imbue(std::locale::classic());
    std::string line;
    std::getline(stream, line);
    if (line != signature) {
        return reject("The save uses an unsupported format.");
    }
    Progress candidate;
    std::string field;
    std::string world;
    if (!(stream >> field >> world) || field != "world" || world != content_.id) {
        return reject("The save is for a different world.");
    }
    if (!(stream >> field >> candidate.animal) || field != "animal" ||
        !content_.animal(candidate.animal)) {
        return reject("The saved animal could not be found.");
    }
    if (!(stream >> field >> candidate.position.x >> candidate.position.z >> candidate.facing) ||
        field != "position" || !std::isfinite(candidate.position.x) ||
        !std::isfinite(candidate.position.z) || !std::isfinite(candidate.facing) ||
        std::abs(candidate.facing) > std::acos(-1.0)) {
        return reject("The saved position is invalid.");
    }
    if (!readSet(stream, "samples", content_.objects.size(), candidate.samples,
                 [&](const std::string& id) {
                     const auto* object = content_.object(id);
                     return object && object->kind == ObjectKind::sample;
                 })) {
        return reject("The saved samples are invalid.");
    }
    if (!readSet(stream, "completed", content_.quests.size(), candidate.completed,
                 [&](const std::string& id) { return content_.quest(id); })) {
        return reject("The saved quests are invalid.");
    }
    if (!readSet(stream, "discovered", content_.objects.size(), candidate.discovered,
                 [&](const std::string& id) { return content_.object(id); })) {
        return reject("The saved discoveries are invalid.");
    }
    if (stream >> field) {
        return reject("The save has unexpected data.");
    }
    for (const auto& id : candidate.samples) {
        if (!candidate.discovered.contains(id)) {
            return reject("A collected sample is missing from the journal.");
        }
    }
    for (const auto& id : candidate.discovered) {
        if (content_.object(id)->kind == ObjectKind::sample && !candidate.samples.contains(id)) {
            return reject("A discovered sample is missing from the collection.");
        }
    }
    for (const auto& id : candidate.completed) {
        const auto& quest = *content_.quest(id);
        if (!candidate.discovered.contains(quest.station) ||
            (!quest.prerequisite.empty() && !candidate.completed.contains(quest.prerequisite))) {
            return reject("Quest progress is missing a prerequisite or discovery.");
        }
        for (const auto& sample : quest.samples) {
            if (!candidate.samples.contains(sample)) {
                return reject("Quest progress is missing a required sample.");
            }
        }
    }
    if (!walkable(candidate.position, candidate)) {
        return reject("The saved position is blocked.");
    }
    progress_ = std::move(candidate);
    dismiss();
    return true;
}

} // namespace wildwood
