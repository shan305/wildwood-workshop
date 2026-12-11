#pragma once

#include "wildwood/content.hpp"

#include <set>

namespace wildwood {

struct Progress {
    std::string animal;
    Point position;
    double facing{};
    std::set<std::string, std::less<>> samples;
    std::set<std::string, std::less<>> completed;
    std::set<std::string, std::less<>> discovered;
};

struct Notice {
    std::string title;
    std::string text;
};

enum class QuestStage { locked, collecting, ready, complete };
std::string_view stageName(QuestStage stage);

class Game {
public:
    explicit Game(Content content);

    const Content& content() const { return content_; }
    const Progress& progress() const { return progress_; }
    const Notice& notice() const { return notice_; }
    std::string_view activeQuest() const { return activeQuest_; }
    bool started() const { return !progress_.animal.empty(); }
    bool finished() const;
    bool select(std::string_view animal);
    bool move(double x, double z, double seconds);
    bool interact();
    bool answer(int choice);
    void dismiss();
    bool open(const Barrier& barrier) const;
    const Object* nearby() const;
    QuestStage stage(const Quest& quest) const;
    std::size_t collected(const Quest& quest) const;
    std::string save() const;
    bool restore(std::string_view source, std::string& error);

private:
    Content content_;
    Progress progress_;
    Notice notice_;
    std::string activeQuest_;

    bool walkable(Point point, const Progress& progress) const;
    void discover(const Object& object);
};

} // namespace wildwood
