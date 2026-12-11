#pragma once

#include "wildwood/game.hpp"

namespace wildwood {

std::string describeWorld(const Content& content);
std::string describeFrame(const Game& game);
std::string describeState(const Game& game);

} // namespace wildwood
