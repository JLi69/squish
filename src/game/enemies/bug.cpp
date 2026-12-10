#include "enemies.hpp"
#include "audio.hpp"

const float BUG_DIG_TIME = 0.8f;

Bug::Bug(int px, int py) {
	initEnemy(px, py, "bug", enemies::DEFAULT_ENEMY_SCALE);

	sprite.shadowScale = glm::vec2(1.0f, 0.25f);
	sprite.shadowOffset = glm::vec2(-0.05f, -0.14f);

	useWalkingAnimation = true;

	moveEnemyTimer.interval = 0.4f;

	digTimer = Timer(BUG_DIG_TIME, true);
}

std::vector<float> Bug::getNeighborDistances(const Level &level) const {
	std::vector<float> distances;
	distances.reserve(4);
	for(int i = 0; i < 4; i++) {
		int tilex = x + enemies::DIRECTION_X[i],
			tiley = y + enemies::DIRECTION_Y[i];
		float dist = level.getDistToPlayerThruTiles(tilex, tiley);
		distances.push_back(dist);
	}
	return distances;
}

void Bug::interactWithLevel(const Level &level, std::stack<LevelUpdate> &levelUpdates) {
	if(level.getWallTile(x + dirx, y + diry).isEmpty()) {
		digTimer.currentTime = digTimer.interval;
		return;
	}

	if(digTimer.currentTime > 0.1f)
		return;

	if(dirx == 0 && diry == 0)
		return;	

	if(!level.getWallTile(x + dirx, y + diry).enemiesCanDestroy)
		return;

	SNDSRC->playid("dig", glm::vec3(float(x), float(y), 0.0f));
	levelUpdates.push(LevelUpdate(x + dirx, y + diry, LevelUpdateType::DESTROY));
}

void Bug::update(float dt) {
	Enemy::update(dt);
	if(digTimer.currentTime < digTimer.interval)
		moveEnemyTimer.currentTime = moveEnemyTimer.interval;
	digTimer.update(dt);
}
