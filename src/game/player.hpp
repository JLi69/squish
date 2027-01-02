#pragma once

#include "actor.hpp"
#include "particles.hpp"
#include "dropped_item.hpp"

const float DEFAULT_PLAYER_SCALE = 1.1f;
const glm::vec2 DEFAULT_PLAYER_OFFSET = glm::vec2(0.0f, 0.4f);

const int DEFAULT_HEALTH = 4;

class Player : public Actor {
	AnimationValue squishyAnimation;
	int health = DEFAULT_HEALTH, maxHealth = DEFAULT_HEALTH;
	float playerDamageTimer = 0.0f;
	float gooBarProgress = 0.0f; // Must be in the range 0.0 to 1.0
public:
	int gooBombCount = 0;
	unsigned int gooCoins = 0;

	// Constructor
	Player(int px, int py);
	void update(float dt) override;
	int getHealth() const;
	int getMaxHealth() const;
	void damage(int amt);
	void heal(int amt);
	bool isDead() const;
	void explode(ParticleList &particles);
	Color getColor() const;
	Color getMultColor() const;
	float getGooBarProgress() const;
	void setGooBarValue(float val);
	bool pickupItem(DroppedItem item);
};
