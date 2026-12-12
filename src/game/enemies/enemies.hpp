#pragma once

#include "actor.hpp"
#include "level.hpp"
#include "player.hpp"
#include "particles.hpp"
#include "colors.hpp"
#include "timer.hpp"
#include <functional>
#include <stack>

namespace enemies {
	const glm::vec2 DEFAULT_ENEMY_OFFSET = glm::vec2(0.0f, 0.3f);
	const float DEFAULT_ENEMY_SCALE = 0.9f;
	
	const int DIRECTION_X[] = { -1, 1,  0, 0 };
	const int DIRECTION_Y[] = {  0, 0, -1, 1 };
	
	const int PRIORITIZE_VERTICAL = 0;
	const int PRIORITIZE_HORIZONTAL = 1;
}

class Enemy : public Actor {
	bool pushActionActive = false;
protected:
	float maxPursueDist = 12.0f;
	AnimationValue squishyAnimation;
	glm::vec2 defaultOffset = glm::vec2(0.0f);
	float defaultScale = 1.0f;	
	int damage = 1;

	int dirx = 0, diry = 0;
	Color bloodColor = colors::RED;
	
	AnimationValue attackOffsetX, attackOffsetY;
	// The rotation of the enemy if they have a walking animation
	AnimationValue walkingAnimation;
	bool walkingAnimationActive = false;
	bool useWalkingAnimation = false;

	float gooAmt = 1.0f / 12.0f;

	unsigned int minGooCoin = 1, maxGooCoin = 3;
	unsigned int currentStep = 0;

	float damageTimer = 0.0f;

	void initEnemy(int px, int py, const std::string &texId, float scale);
	void tryPushing(int dirx, int diry);
public:
	int health = 1, maxHealth = 1;
	Timer moveEnemyTimer;
	Timer attackTimer;
	bool attackAnimationActive = false;
	bool canGiveGoo = false;
	bool canPushEnemy = true;

	void updateCurrentStep();
	void setDir(int dx, int dy);
	void update(float dt) override;
	virtual void moveEnemy(Level &level);
	virtual std::vector<float> getNeighborDistances(const Level &level) const;
	virtual void updateDir(const Level &level, const Player &player);

	int getDirX() const;
	int getDirY() const;

	bool uncollide(Level &level);
	bool isInsideTile(const Level &level) const;

	virtual void squish(ParticleList &particles) const;
	virtual void interactWithEnemies(std::vector<std::unique_ptr<Enemy>> &enemies) {}
	virtual void interactWithLevel(const Level &level, std::stack<LevelUpdate> &levelUpdates) {}
	virtual void interactWithPlayer(Player &player) {}

	virtual bool canAttackPlayer(const Player &player);
	virtual void attackPlayer(Player &player);
	void applyDamage(int amt);

	glm::vec2 getDisplayPos() const override;
	virtual Color getColor() const;
	virtual Color getMultColor() const;

	float getGooAmt() const;
	// Randomly generate the number of goo coins the player receives
	unsigned int getGooCoins() const;

	bool isDead() const;

	bool activatePushing(const Level &level);
};

class Slime : public Enemy {
public:
	Slime(int px, int py);
	void updateDir(const Level &level, const Player &player) override;
};

class Snake : public Enemy {
public:
	Snake(int px, int py);
};

class BlueSlime : public Slime {
public:
	BlueSlime(int px, int py);
};

class Bug : public Enemy {
	Timer digTimer;
public:
	Bug(int px, int py);
	std::vector<float> getNeighborDistances(const Level &level) const override;
	void interactWithLevel(const Level &level, std::stack<LevelUpdate> &levelUpdates) override;
	void update(float dt) override;
};

class Eyeball : public Enemy {
public:
	Eyeball(int px, int py);
	void updateDir(const Level &level, const Player &player) override;
};

class SkeletonWarrior : public Enemy {
public:
	SkeletonWarrior(int px, int py);
};

typedef std::function<std::unique_ptr<Enemy>(int, int)> EnemySpawner;
typedef std::vector<std::pair<int, EnemySpawner>> EnemySpawnWeights;
typedef std::vector<std::unique_ptr<Enemy>> EnemyList;

EnemySpawner getRandEnemy(const EnemySpawnWeights &weights, unsigned int randval);
