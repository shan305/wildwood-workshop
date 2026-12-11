#pragma once

#include "wildwood/game.hpp"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <sstream>
#include <stdexcept>

namespace test {

inline void require(bool condition, const char* expression, const char* file, int line) {
    if (!condition) {
        throw std::runtime_error(std::string(file) + ":" + std::to_string(line) + ": " + expression);
    }
}

#define CHECK(expression) ::test::require(static_cast<bool>(expression), #expression, __FILE__, __LINE__)

inline bool near(double actual, double expected, double tolerance = 1e-8) {
    return std::abs(actual - expected) <= tolerance;
}

inline std::string read(const std::filesystem::path& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        throw std::runtime_error("Cannot read " + path.string());
    }
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return buffer.str();
}

struct Fixture {
    std::string world;
    std::string questions;

    wildwood::Content content() const {
        std::string error;
        auto result = wildwood::loadContent(world, questions, error);
        if (!result) {
            throw std::runtime_error(error);
        }
        return std::move(*result);
    }

    wildwood::Game game(std::string_view animal = {}) const {
        wildwood::Game instance(content());
        if (!animal.empty()) {
            CHECK(instance.select(animal));
        }
        return instance;
    }
};

inline std::string replace(std::string input, std::string_view before, std::string_view after) {
    const auto offset = input.find(before);
    CHECK(offset != std::string::npos);
    input.replace(offset, before.size(), after);
    return input;
}

inline void go(wildwood::Game& game, double x, double z) {
    const auto* animal = game.content().animal(game.progress().animal);
    CHECK(animal);
    constexpr double seconds = 0.06;
    const double step = animal->speed * seconds;
    for (int index = 0; index < 260; ++index) {
        const auto point = game.progress().position;
        const double dx = x - point.x;
        const double dz = z - point.z;
        if (std::hypot(dx, dz) < 0.001) {
            return;
        }
        CHECK(game.move(dx / std::max(step, std::hypot(dx, dz)),
                        dz / std::max(step, std::hypot(dx, dz)), seconds));
    }
    throw std::runtime_error("Could not reach waypoint");
}

inline void use(wildwood::Game& game, std::string_view object) {
    CHECK(game.nearby());
    CHECK(game.nearby()->id == object);
    CHECK(game.interact());
}

inline void bridge(wildwood::Game& game) {
    go(game, -7, 8);
    use(game, "cedar");
    go(game, -6, 2);
    use(game, "maple");
    go(game, 6, 5);
    use(game, "willow");
    go(game, 0, 2.2);
    use(game, "bridge-post");
    CHECK(game.answer(1));
}

using Case = std::pair<const char*, std::function<void(const Fixture&)>>;

inline int run(int argc, char** argv, std::initializer_list<Case> cases) {
    if (argc != 2) {
        std::cerr << "Pass the content directory\n";
        return 2;
    }
    const std::filesystem::path directory(argv[1]);
    const Fixture fixture{read(directory / "glade.world"), read(directory / "glade.questions")};
    int failed{};
    for (const auto& [name, execute] : cases) {
        try {
            execute(fixture);
            std::cout << "PASS " << name << '\n';
        } catch (const std::exception& error) {
            ++failed;
            std::cerr << "FAIL " << name << ": " << error.what() << '\n';
        }
    }
    std::cout << cases.size() - failed << '/' << cases.size() << " cases passed\n";
    return failed == 0 ? 0 : 1;
}

} // namespace test
