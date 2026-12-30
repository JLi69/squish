#include "enemies.hpp"

Eyeball::Eyeball(int px, int py) {
	initEnemy(px, py, "eyeball", enemies::DEFAULT_ENEMY_SCALE);

	sprite.shadowScale = glm::vec2(1.1f, 0.4f);
	sprite.shadowOffset = glm::vec2(0.0f, -0.135f);
	sprite.offset.y += 0.005f;

	moveEnemyTimer.interval = 0.6f;

	useWalkingAnimation = true;

	canPushEnemy = false;

	minGooCoin = 3;
	maxGooCoin = 5;

	gooAmt *= 1.5f;
}

void Eyeball::updateDir(const Level &level, const Player &player) {
	if(player.isDead()) {
		setDir(0, 0);
		return;
	}

	// Check if we are in a straight line with the player
	if(x == player.x || y == player.y) {	
		// Set the direction we should be going in
		int dx = 0, dy = 0;
		if(x < player.x)
			dx = 1;
		else if(y < player.y)
			dy = 1;
		else if(x > player.x)
			dx = -1;
		else if(y > player.y)
			dy = -1;

		int currentX = x, currentY = y;
		// Count the number of pushable blocks in between the enemy and player
		int blocksInBetween = 0;
		// There is an immovable block between us and the player
		bool blocked = false;
		while(currentX != player.x || currentY != player.y) {
			currentX += dx;
			currentY += dy;
			// Empty tile, ignore
			if(level.getWallTile(currentX, currentY).isEmpty())
				continue;
			// We can push the tile
			if(level.getWallTile(currentX, currentY).canPush) {
				blocksInBetween++;
				continue;
			}
			// Block can't be moved
			blocked = true;
		}

		// We must be within range, not be blocked by an immovable block,
		// and have at most one movable block in between
		int dist = std::max(std::abs(player.x - x), std::abs(player.y - y));
		if(dist <= int(std::ceil(maxPursueDist)) && !blocked && blocksInBetween <= 1) {	
			setDir(dx, dy);
			// Try to push a block
			if(!level.getWallTile(x + dx, y + dy).isEmpty()) {
				tryPushing(dx, dy);
				// Reset the attack timer
				attackTimer.currentTime = attackTimer.interval;
			}
			return;	
		}
	}
	Enemy::updateDir(level, player);
}
