#ifndef TYPES_H
#define TYPES_H

#include <SFML/Graphics.hpp>
#include <string>

// ===== 3 ENUM =====
enum BallType { CUE_BALL, OBJECT_BALL };
enum GameState { STATE_MENU, STATE_NAME_INPUT, STATE_PLAYING, STATE_GAME_OVER, STATE_HOWTO, STATE_SETTING };
enum ScreenType { SCREEN_MAIN_MENU, SCREEN_NAME_INPUT, SCREEN_GAME, SCREEN_RESULT };

// ===== 2 STRUCT =====
struct Pocket {
    sf::Vector2f center;
    float radius;
};

struct Button {
    sf::FloatRect bounds;
    std::string label;
    bool isHovered;
};

#endif
