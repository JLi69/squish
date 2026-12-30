#include "enemies.hpp"
#include "random_utils.hpp"
#include "audio.hpp"
#include <cmath>

const float ENEMY_DAMAGE_FLASH_TIME = 0.5f;

void Enemy::initEnemy(int px, int py, const std::string &texId, float scale) {
	x = px;
	y = py;

	defaultOffset = enemies::DEFAULT_ENEMY_OFFSET * scale / enemies::DEFAULT_ENEMY_SCALE;
	defaultScale = scale;

	sprite = Sprite(texId, glm::vec2(0.0f, 0.0f));
	sprite.offset = defaultOffset;
	sprite.scale = glm::vec2(defaultScale, defaultScale);	

	moveEnemyTimer = Timer(1.0f, true);
	moveEnemyTimer.currentTime = randf_range(0.0f, 1.0f);
	attackTimer = Timer(0.75f, true);

	squishyAnimation = AnimationValue(defaultScale - 0.05f, defaultScale + 0.05f, 0.5f);
	squishyAnimation.time = randf_range(0.0f, 1.0f);
	squishyAnimation.loop = true;

	health = maxHealth;

	// Randomize the direction the enemy is initially facing
	if(rand() % 2 == 0)
		sprite.flip = true;
	else
		sprite.flip = false;

	// Randomize the direction the 'squish' animation is going in
	if(rand() % 2 == 0)
		squishyAnimation.direction = -1.0f;
	else
		squishyAnimation.direction = 1.0f;
}

void Enemy::updateCurrentStep() {
	currentStep++;
}

void Enemy::setDir(int dx, int dy) {
	dirx = dx;
	diry = dy;
}

void Enemy::update(float dt) {
	Actor::update(dt);	

	if(attackOffsetX.time <= 0.0f || attackOffsetY.time <= 0.0f)
		attackAnimationActive = false;	

	if(attackAnimationActive) {
		attackOffsetX.update(dt);
		attackOffsetY.update(dt);
	}
	
	// Update walking animation
	if(useWalkingAnimation && !(dirx == 0 && diry == 0) && !walkingAnimationActive) {
		// Switch on the walking animation
		walkingAnimationActive = true;
		walkingAnimation = AnimationValue(-5.0f, 5.0f, TRANSLATION_ANIMATION_LENGTH * 0.8f);
		if(rand() % 2 == 0)
			walkingAnimation.direction *= -1.0f;
		walkingAnimation.loop = true;
		walkingAnimation.time = 0.5f;
	}
	else if(dirx == 0 && diry == 0 && walkingAnimationActive) {
		walkingAnimationActive = false;
		squishyAnimation.time = randf_range(0.0f, 1.0f);
	}

	if(useWalkingAnimation && walkingAnimationActive) {
		sprite.rotation = walkingAnimation.value();
		if(translationAnimationActive) {
			float factor = 8.0f * (1.0f - std::pow(2.0f * translateX.time - 1.0f, 6.0f));
			sprite.rotation *= factor;
		}
		walkingAnimation.update(dt);
	}
	else if(useWalkingAnimation)
		sprite.rotation = 0.0f;

	if(!walkingAnimationActive)
		squishyAnimation.update(dt);
	else
		squishyAnimation.time = 0.0f;
	sprite.scale.y = squishyAnimation.value();
	sprite.offset.y = defaultOffset.y + (sprite.scale.y - defaultScale) / 2.0f;

	damageTimer = std::max(damageTimer - dt, 0.0f);
	sprite.color = getColor();
	if(sprite.multColor.a < 1.0f)
		sprite.multColor.a = std::min(sprite.multColor.a + dt * 2.0f, 1.0f);
	sprite.multColor = getMultColor();
}

void Enemy::moveEnemy(Level &level) {
	if(!level.getWallTile(x + dirx, y + diry).isEmpty() || level.isBlocked(x + dirx, y + diry))
		return;
	for(int dx = -1; dx <= 1; dx++) {
		for(int dy = -1; dy <= 1; dy++) {
			std::pair<int, int> pos = { x + dirx + dx, y + diry + dy };
			if(!level.getPushedTiles().count(pos))
				continue;
			const PushedTile &pushed = level.getPushedTiles().at(pos);
			if(pushed.destinationX == x + dirx && pushed.destinationY == y + diry)
				return;
		}
	}
	glm::vec2 displayPos = getDisplayPos();
	x += dirx;
	y += diry;
	activateTranslationAnimation(displayPos.x, float(x), displayPos.y, float(y));
}

std::vector<float> Enemy::getNeighborDistances(const Level &level) const {
	std::vector<float> distances;
	distances.reserve(4);
	for(int i = 0; i < 4; i++) {
		int tilex = x + enemies::DIRECTION_X[i],
			tiley = y + enemies::DIRECTION_Y[i];
		float dist = level.getDistToPlayer(tilex, tiley);
		distances.push_back(dist);
	}
	return distances;
}

void Enemy::updateDir(const Level &level, const Player &player) {
	if(translationAnimationActive)
		return;
	if(player.isDead()) {
		setDir(0, 0);
		return;
	}

	std::vector<float> distances = getNeighborDistances(level);
	float minDist = INFINITY;
	for(auto dist : distances) {
		if(dist > maxPursueDist)
			continue;
		minDist = std::min(dist, minDist);
	}

	// Get the possible directions the enemy can move in
	std::vector<int> directions;
	for(int i = 0; i < distances.size(); i++) {
		float dist = distances.at(i);
		if(dist == minDist && dist != INFINITY)
			directions.push_back(i);
	}

	int dirIndex = -1;
	if(directions.empty()) {
		setDir(0, 0);
		return;
	}
	else {
		dirIndex = directions.at(0);

		// Attempt to see if we can go in the 'preferred' direction
		// We alternate between up and down in order to have the enemy
		// move in a more natural 'diagonal' pattern
		for(const int index : directions) {
			if(currentStep % 2 == enemies::PRIORITIZE_VERTICAL) {
				// Vertical
				if(enemies::DIRECTION_Y[index] == 0)
					continue;
				dirIndex = index;
			}
			else if(currentStep % 2 == enemies::PRIORITIZE_HORIZONTAL) {
				// Horizontal
				if(enemies::DIRECTION_X[index] == 0)
					continue;
				dirIndex = index;
			}
		}
	}
	
	setDir(enemies::DIRECTION_X[dirIndex], enemies::DIRECTION_Y[dirIndex]);

	if(dirx < 0)
		sprite.flip = true;
	else if(dirx > 0)
		sprite.flip = false;
}

int Enemy::getDirX() const {
	return dirx;
}

int Enemy::getDirY() const {
	return diry;
}

bool Enemy::uncollide(Level &level) {
	if(!isInsideTile(level))
		return true;
	if(translationAnimationActive) {
		x += dirx;
		y += diry;
		glm::vec2 displayPos = getDisplayPos();
		float timeX = translateX.length * translateX.time;
		float timeY = translateY.length * translateY.time;
		activateTranslationAnimation(displayPos.x, float(x), displayPos.y, float(y));
		translateX.length = timeX;
		translateY.length = timeY;
		dirx = 0;
		diry = 0;
		return !isInsideTile(level);
	}
	moveEnemy(level);
	return !isInsideTile(level);
}

bool Enemy::isInsideTile(const Level &level) const {
	if(!level.getWallTile(x, y).isEmpty())
		return true;
	if(level.isBlocked(x, y))
		return true;
	for(int dx = -1; dx <= 1; dx++) {
		for(int dy = -1; dy <= 1; dy++) {
			std::pair<int, int> pos = { x + dx, y + dy };
			if(!level.getPushedTiles().count(pos))
				continue;
			const PushedTile &pushedTile = level.getPushedTiles().at(pos);
			if(pushedTile.destinationX == x && pushedTile.destinationY == y)
				return true;
		}
	}
	return false;
}

void Enemy::squish(ParticleList &particles) const {
	int count = rand() % 6 + 10;
	glm::vec2 center = glm::vec2(float(x), float(y)) + sprite.offset;
	float floory = float(y) + sprite.shadowOffset.y - 0.06f;
	addBloodParticles(particles, count, center, bloodColor, floory);
	SNDSRC->playid("splat", glm::vec3(x, y, 0.0f));
}

bool Enemy::canAttackPlayer(const Player &player) {
	int dist = std::abs(player.x - x) + std::abs(player.y - y);
	return dist <= 1;
}

void Enemy::attackPlayer(Player &player) {
	if(player.isDead()) {
		attackAnimationActive = false;
		return;
	}

	attackOffsetX = AnimationValue(0.0f, (float(player.x) - float(x)) * 0.35f, 0.15f);
	attackOffsetX.loop = true;
	attackOffsetX.time = 0.01f;
	attackOffsetY = AnimationValue(0.0f, (float(player.y) - float(y)) * 0.5f, 0.15f);
	attackOffsetY.loop = true;
	attackOffsetY.time = 0.01f;
	attackAnimationActive = true;
	player.damage(damage);
}

glm::vec2 Enemy::getDisplayPos() const {
	if(attackAnimationActive) {
		glm::vec2 offset = glm::vec2(attackOffsetX.value(), attackOffsetY.value());
		return Actor::getDisplayPos() + offset;
	}
	return Actor::getDisplayPos();
}

EnemySpawner getRandEnemy(const EnemySpawnWeights &weights, unsigned int randval) {
	unsigned int total = 0;
	for(const auto &weight : weights)
		total += weight.first;

	unsigned int val = (randval % total) + 1;
	unsigned int current = 0;
	for(const auto &weight : weights) {
		current += weight.first;
		if(current >= val)
			return weight.second;
	}

	return [&](int x, int y) {
		return nullptr;
	};
}

float Enemy::getGooAmt() const {
	if(!canGiveGoo)
		return 0.0f;
	return gooAmt;
}

unsigned int Enemy::getGooCoins() const {
	if(!canGiveGoo)
		return 0;
	return rand() % (maxGooCoin - minGooCoin + 1) + minGooCoin;
}

bool Enemy::isDead() const {
	return health <= 0;
}

void Enemy::tryPushing(int dirx, int diry) {
	setDir(dirx, diry);
	pushActionActive = true;
}

bool Enemy::activatePushing(const Level &level) {
	if(!pushActionActive)
		return false;

	pushActionActive = false;
	if(level.getWallTile(x + dirx, y + diry).isEmpty())
		return false;

	if(!level.getWallTile(x + dirx, y + diry).canPush)
		return false;
	
	return true;
}

void Enemy::applyDamage(int amt) {
	health = std::max(health - amt, 0);
	damageTimer = ENEMY_DAMAGE_FLASH_TIME;
	attackTimer.currentTime = attackTimer.interval;
	if(!isDead())
		SNDSRC->playid("splat", glm::vec3(x, y, 0.0f), 0.3f);
}

Color Enemy::getColor() const {
	float t = damageTimer / ENEMY_DAMAGE_FLASH_TIME;
	return colors::RED * t + colors::BLACK * (1.0f - t);
}

Color Enemy::getMultColor() const {
	float t = damageTimer / ENEMY_DAMAGE_FLASH_TIME;
	Color col = Color(1.0f, 0.4f, 0.4f, 1.0f) * t + colors::WHITE * (1.0f - t);
	// Alpha
	col.a = sprite.multColor.a;
	return col;
}
