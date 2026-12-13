#include "enemies.hpp"

SkeletonWarrior::SkeletonWarrior(int px, int py) {
	maxHealth = 2;
	initEnemy(px, py, "skeleton_warrior", 1.2f);

	sprite.shadowScale = glm::vec2(1.0f, 0.4f);
	sprite.shadowOffset = glm::vec2(0.01f, -0.18f);

	moveEnemyTimer.interval = 0.6f;

	useWalkingAnimation = true;

	canPushEnemy = false;

	minGooCoin = 8;
	maxGooCoin = 10;

	gooAmt = 0.0f;

	bloodColor = colors::WHITE;

	damage = 2;
}
