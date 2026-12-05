#include "enemies.hpp"

Eyeball::Eyeball(int px, int py) {
	initEnemy(px, py, "eyeball", 0.9f);

	sprite.shadowScale = glm::vec2(1.1f, 0.4f);
	sprite.shadowOffset = glm::vec2(0.0f, -0.14f);

	moveEnemyTimer.interval = 0.6f;

	useWalkingAnimation = true;

	canPush = false;

	minGooCoin = 3;
	maxGooCoin = 5;
}
