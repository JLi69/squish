#include "enemies.hpp"

Snake::Snake(int px, int py) {
	initEnemy(px, py, "snake", 0.9f);

	sprite.shadowScale = glm::vec2(1.0f, 0.4f);
	sprite.shadowOffset = glm::vec2(0.0f, -0.12f);	
}
