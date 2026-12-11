#include "wildwood/wire.hpp"

#include <emscripten/emscripten.h>

namespace {

std::optional<wildwood::Game> game;
std::string output;
std::string error;

} // namespace

extern "C" {

EMSCRIPTEN_KEEPALIVE int ww_init(const char* world, const char* questions) {
    auto content = wildwood::loadContent(world, questions, error);
    if (!content) {
        return 0;
    }
    game.emplace(std::move(*content));
    return 1;
}

EMSCRIPTEN_KEEPALIVE const char* ww_error() { return error.c_str(); }

EMSCRIPTEN_KEEPALIVE const char* ww_world() {
    output = game ? wildwood::describeWorld(game->content()) : "{}";
    return output.c_str();
}

EMSCRIPTEN_KEEPALIVE const char* ww_frame() {
    output = game ? wildwood::describeFrame(*game) : "{}";
    return output.c_str();
}

EMSCRIPTEN_KEEPALIVE const char* ww_state() {
    output = game ? wildwood::describeState(*game) : "{}";
    return output.c_str();
}

EMSCRIPTEN_KEEPALIVE int ww_select(const char* animal) {
    return game && game->select(animal);
}

EMSCRIPTEN_KEEPALIVE int ww_move(double x, double z, double seconds) {
    return game && game->move(x, z, seconds);
}

EMSCRIPTEN_KEEPALIVE int ww_interact() { return game && game->interact(); }

EMSCRIPTEN_KEEPALIVE int ww_answer(int choice) { return game && game->answer(choice); }

EMSCRIPTEN_KEEPALIVE void ww_dismiss() {
    if (game) {
        game->dismiss();
    }
}

EMSCRIPTEN_KEEPALIVE const char* ww_save() {
    output = game ? game->save() : "";
    return output.c_str();
}

EMSCRIPTEN_KEEPALIVE int ww_restore(const char* source) {
    return game && game->restore(source, error);
}

} // extern "C"
