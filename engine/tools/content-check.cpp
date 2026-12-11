#include "wildwood/audit.hpp"

#include <fstream>
#include <iostream>
#include <sstream>

namespace {

bool readFile(const char* path, std::string& text) {
    std::ifstream input(path, std::ios::binary);
    if (!input) {
        std::cerr << "Cannot read " << path << '\n';
        return false;
    }
    std::ostringstream buffer;
    buffer << input.rdbuf();
    text = buffer.str();
    return !input.bad();
}

void list(const char* title, const std::vector<std::string>& ids) {
    std::cout << title << '\n';
    for (const auto& id : ids) {
        std::cout << "  " << id << '\n';
    }
}

} // namespace

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "Usage: content-check WORLD QUESTIONS\n";
        return 2;
    }
    std::string world;
    std::string questions;
    if (!readFile(argv[1], world) || !readFile(argv[2], questions)) {
        return 2;
    }
    std::string error;
    const auto content = wildwood::loadContent(world, questions, error);
    if (!content) {
        std::cerr << error << '\n';
        return 1;
    }
    std::cout << content->name << " (" << content->id << ")\n"
              << content->animals.size() << " animals, " << content->objects.size()
              << " objects, " << content->quests.size() << " quests, "
              << content->questions.size() << " questions\n";
    const auto result = wildwood::auditContent(*content);
    list("Reachable quest order", result.progression);
    if (!result.unreachableQuests.empty()) {
        list("Unreachable quests", result.unreachableQuests);
    }
    if (!result.unreachableObjects.empty()) {
        list("Unreachable objects", result.unreachableObjects);
    }
    return result.unreachableQuests.empty() && result.unreachableObjects.empty() ? 0 : 1;
}
