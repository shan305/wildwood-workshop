#include "wildwood/audit.hpp"

#include <algorithm>
#include <cmath>
#include <deque>
#include <numeric>
#include <set>

namespace wildwood {
namespace {

using Completed = std::set<std::string, std::less<>>;
constexpr double clearance = 1e-7;

// Split the world at every obstacle edge. Each rectangular cell has uniform
// walkability, so a narrow passage is evaluated without a fixed grid size.
class Navigation {
public:
    Navigation(const Content& content, const Completed& completed) {
        boundary_ = {
            content.bounds.left + playerRadius,
            content.bounds.near + playerRadius,
            content.bounds.right - playerRadius,
            content.bounds.far - playerRadius
        };
        if (boundary_.left >= boundary_.right || boundary_.near >= boundary_.far) {
            return;
        }
        x_ = {boundary_.left, boundary_.right};
        z_ = {boundary_.near, boundary_.far};
        for (const auto& barrier : content.barriers) {
            if (!completed.contains(barrier.requiredQuest)) {
                addBarrier(barrier.area);
            }
        }
        unique(x_);
        unique(z_);
        const auto cells = (x_.size() - 1) * (z_.size() - 1);
        visited_.assign(cells, false);
        if (!walkable(content.spawn)) {
            return;
        }
        traverse(locate(x_, content.spawn.x), locate(z_, content.spawn.z));
    }

    bool reaches(const Object& object) const {
        if (visited_.empty()) {
            return false;
        }
        const auto radius = object.reach - clearance;
        const double range = radius * radius;
        const auto point = object.position;
        const auto fromX = locate(x_, point.x - radius);
        const auto toX = locate(x_, point.x + radius);
        const auto fromZ = locate(z_, point.z - radius);
        const auto toZ = locate(z_, point.z + radius);
        for (auto z = fromZ; z <= toZ; ++z) {
            for (auto x = fromX; x <= toX; ++x) {
                if (!visited_[index(x, z)]) {
                    continue;
                }
                const double dx = point.x - std::clamp(point.x, x_[x], x_[x + 1]);
                const double dz = point.z - std::clamp(point.z, z_[z], z_[z + 1]);
                if (dx * dx + dz * dz <= range) {
                    return true;
                }
            }
        }
        return false;
    }

private:
    Rectangle boundary_;
    std::vector<Rectangle> solid_;
    std::vector<double> x_;
    std::vector<double> z_;
    std::vector<bool> visited_;

    void addBarrier(const Rectangle& area) {
        const Rectangle expanded{
            area.left - playerRadius,
            area.near - playerRadius,
            area.right + playerRadius,
            area.far + playerRadius
        };
        solid_.push_back(expanded);
        x_.push_back(std::clamp(expanded.left, boundary_.left, boundary_.right));
        x_.push_back(std::clamp(expanded.right, boundary_.left, boundary_.right));
        z_.push_back(std::clamp(expanded.near, boundary_.near, boundary_.far));
        z_.push_back(std::clamp(expanded.far, boundary_.near, boundary_.far));
    }

    static void unique(std::vector<double>& coordinates) {
        std::sort(coordinates.begin(), coordinates.end());
        coordinates.erase(std::unique(coordinates.begin(), coordinates.end()), coordinates.end());
    }

    static std::size_t locate(const std::vector<double>& edges, double coordinate) {
        const auto next = std::upper_bound(edges.begin(), edges.end(), coordinate);
        const auto index = std::distance(edges.begin(), next);
        return static_cast<std::size_t>(std::clamp<std::ptrdiff_t>(index - 1, 0, edges.size() - 2));
    }

    bool walkable(Point point) const {
        return boundary_.contains(point) &&
            std::none_of(solid_.begin(), solid_.end(), [&](const Rectangle& barrier) {
                return barrier.contains(point);
            });
    }

    std::size_t index(std::size_t x, std::size_t z) const {
        return z * (x_.size() - 1) + x;
    }

    Point center(std::size_t x, std::size_t z) const {
        return {std::midpoint(x_[x], x_[x + 1]), std::midpoint(z_[z], z_[z + 1])};
    }

    void traverse(std::size_t originX, std::size_t originZ) {
        std::deque<std::pair<std::size_t, std::size_t>> queue;
        queue.emplace_back(originX, originZ);
        visited_[index(originX, originZ)] = true;
        while (!queue.empty()) {
            const auto [x, z] = queue.front();
            queue.pop_front();
            const auto here = center(x, z);
            const auto visit = [&](std::size_t nextX, std::size_t nextZ, Point edge) {
                const auto cell = index(nextX, nextZ);
                if (!visited_[cell] && walkable(edge) && walkable(center(nextX, nextZ))) {
                    visited_[cell] = true;
                    queue.emplace_back(nextX, nextZ);
                }
            };
            if (x > 0) {
                visit(x - 1, z, {x_[x], here.z});
            }
            if (x + 2 < x_.size()) {
                visit(x + 1, z, {x_[x + 1], here.z});
            }
            if (z > 0) {
                visit(x, z - 1, {here.x, z_[z]});
            }
            if (z + 2 < z_.size()) {
                visit(x, z + 1, {here.x, z_[z + 1]});
            }
        }
    }
};

bool achievable(const Content& content, const Quest& quest, const Completed& completed,
                const Navigation& navigation) {
    if (completed.contains(quest.id) ||
        (!quest.prerequisite.empty() && !completed.contains(quest.prerequisite))) {
        return false;
    }
    return navigation.reaches(*content.object(quest.station)) &&
        std::all_of(quest.samples.begin(), quest.samples.end(), [&](const std::string& sample) {
            return navigation.reaches(*content.object(sample));
        });
}

} // namespace

AuditReport auditContent(const Content& content) {
    AuditReport report;
    Completed completed;
    for (;;) {
        const Navigation navigation(content, completed);
        std::vector<std::string> available;
        for (const auto& quest : content.quests) {
            if (achievable(content, quest, completed, navigation)) {
                available.push_back(quest.id);
            }
        }
        if (available.empty()) {
            for (const auto& quest : content.quests) {
                if (!completed.contains(quest.id)) {
                    report.unreachableQuests.push_back(quest.id);
                }
            }
            for (const auto& object : content.objects) {
                if (!navigation.reaches(object)) {
                    report.unreachableObjects.push_back(object.id);
                }
            }
            return report;
        }
        for (const auto& quest : available) {
            completed.insert(quest);
            report.progression.push_back(quest);
        }
    }
}

} // namespace wildwood
