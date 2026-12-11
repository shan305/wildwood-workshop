#pragma once

#include <array>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace wildwood {

struct Point {
    double x{};
    double z{};
};

struct Rectangle {
    double left{};
    double near{};
    double right{};
    double far{};

    bool contains(Point point, double margin = 0) const;
};

enum class ObjectKind { sample, station, sign, landmark };

struct Animal {
    std::string id;
    std::string name;
    std::string species;
    std::string description;
    std::string color;
    double speed{};
};

struct Barrier {
    std::string id;
    Rectangle area;
    std::string requiredQuest;
};

struct Object {
    std::string id;
    ObjectKind kind{};
    std::string name;
    Point position;
    double reach{};
    std::string text;
};

struct Question {
    std::string id;
    std::string topic;
    std::string prompt;
    std::array<std::string, 3> answers;
    int correct{};
    std::string clue;
    std::string explanation;
};

struct Quest {
    std::string id;
    std::string name;
    std::string station;
    std::string question;
    std::vector<std::string> samples;
    std::string prerequisite;
    std::string reward;
};

struct Content {
    std::string id;
    std::string name;
    Rectangle bounds;
    Point spawn;
    std::vector<Animal> animals;
    std::vector<Barrier> barriers;
    std::vector<Object> objects;
    std::vector<Quest> quests;
    std::vector<Question> questions;

    const Animal* animal(std::string_view key) const;
    const Object* object(std::string_view key) const;
    const Quest* quest(std::string_view key) const;
    const Quest* stationQuest(std::string_view key) const;
    const Question* question(std::string_view key) const;
};

inline constexpr double playerRadius = 0.36;

std::string_view objectKindName(ObjectKind kind);
std::optional<Content> loadContent(std::string_view world, std::string_view questions,
                                   std::string& error);

} // namespace wildwood
