#include "engine/core/Application.hpp"
#include "game/Game.hpp"

int main()
{
    wg::game::Game game;
    wg::engine::Application app { game };

    if (!app.initialize()) {
        return 1;
    }

    app.run();
    app.shutdown();
    return 0;
}
