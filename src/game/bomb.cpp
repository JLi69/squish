#include "bomb.hpp"
#include "audio.hpp"
#define _USE_MATH_DEFINES
#include <cmath>

const float BOMB_EXPLOSION_TIME = 2.0f;
const float POWER = 2.0f;

Bomb::Bomb(int px, int py) {
	initEnemy(px, py, "goo_bomb", 0.9f);

	moveEnemyTimer.active = false;
	defaultOffset += glm::vec2(0.05f, -0.1f);
	sprite.offset = defaultOffset;
	sprite.flip = false;

	sprite.shadowScale = glm::vec2(1.0f, 0.3f);
	sprite.shadowOffset = glm::vec2(0.0f, -0.225f);

	sprite.rotation = -20.0f;

	bloodColor = colors::SLIME_GREEN;

	gooAmt = 0.0f;
	damage = 4;
	setDir(0, 0);
	minGooCoin = 0;
	maxGooCoin = 0;

	explosionTimer = Timer(BOMB_EXPLOSION_TIME, false);
}

void Bomb::update(float dt) {
	Enemy::update(dt);
	// Explode
	if(explosionTimer.update(dt))
		health = 0;
}

void Bomb::interactWithPlayer(Player &player) {
	if(health > 0)
		return;

	// Explode, damage player
	int distx = abs(player.x - x),
		disty = abs(player.y - y);
	if(distx > 1 || disty > 1)
		return;
	player.damage(damage);
}

void Bomb::interactWithEnemies(EnemyList &enemies) {
	if(health > 0)
		return;

	// Explode, damage nearby enemies
	for(auto &enemy : enemies) {
		if(enemy == nullptr)
			continue;
		int distx = abs(enemy->x - x),
			disty = abs(enemy->y - y);
		if(distx > 1 || disty > 1)
			continue;
		enemy->applyDamage(damage);
	}
}

void Bomb::squish(ParticleList &particles) const {
	glm::vec2 center = glm::vec2(float(x), float(y)) + sprite.offset;
	center.y += 0.1f;
	addExplosion(particles, 24, center, colors::SLIME_GREEN);
	SNDSRC->playid("explosion", glm::vec3(center, 0.0f));
}

void Bomb::interactWithLevel(const Level &level, std::stack<LevelUpdate> &levelUpdates) {
	if(health > 0)
		return;

	for(int ix = x - 1; ix <= x + 1; ix++)
		for(int iy = y - 1; iy <= y + 1; iy++)
			levelUpdates.push(LevelUpdate(ix, iy, LevelUpdateType::DESTROY));
}

void Bomb::updateDir(const Level &level, const Player &player) {
	setDir(0, 0);
}

bool Bomb::canAttackPlayer(const Player &player) {
	return false;
}

Color Bomb::getColor() const {
	if(explosionTimer.currentTime < 1.5f) {
		float time = 1.5f - explosionTimer.currentTime;
		float sine = sinf(4.0f * powf(powf(3.0 * M_PI / 2.0, 1.0 / POWER) + time, POWER));
		float sample_point = (sine + 1.0) / 2.0;
		return (1.0f - sample_point) * colors::BLACK + sample_point * colors::SLIME_GREEN * 0.5f;
	}
	return Enemy::getColor();
}
