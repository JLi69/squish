#pragma once

#include "sprite.hpp"
#include <vector>
#include "colors.hpp"
#include "tilemap.hpp"
#include <memory>

struct Particle {
	Sprite sprite = Sprite("", glm::vec2(0.0f));
	std::string texture = "";
	glm::vec2 textureOffset = glm::vec2(0.0f);
	glm::vec2 textureScale = glm::vec2(1.0f);
	glm::vec2 position = glm::vec2(0.0f);
	Color color = colors::WHITE;
	float floory = 0.0f;

	float currentScale = 1.0f;
	glm::vec2 defaultShadowScale;
	glm::vec2 defaultSpriteScale;
	glm::vec2 vel = glm::vec2(0.0f);

	float gravity = 32.0f;
	bool floorAffected = true;
	float time = 0.0f;
	float z = -1.0f;

	virtual void update(float dt);
	virtual bool finished() const;
};

struct SplatParticle : Particle {
	SplatParticle(glm::vec2 pos, Color col, float y);
	void update(float dt) override;
	bool finished() const override;
};

struct ExplosionParticle : Particle {
	float rotationDir = 1.0f;
	ExplosionParticle(glm::vec2 pos, Color col);
	void update(float dt) override;
	bool finished() const override;
};

struct TrailParticle : Particle {
	float rotationSpeed = 0.0f;
	float particleLifetime = 0.0f;
	TrailParticle(glm::vec2 pos, float scale, float lifetime, Color col);
	void update(float dt) override;
	bool finished() const override;
};

typedef std::vector<std::unique_ptr<Particle>> ParticleList;

void addBloodParticles(
	ParticleList &particles,
	int count,
	glm::vec2 center,
	Color bloodColor,
	float floory
);
void addExplosion(ParticleList &particles, int count, glm::vec2 center, Color color);
void addTileParticles(ParticleList &particles, int count, glm::vec2 center, Tile tile);

struct TrailGenerator {
	std::vector<glm::vec2> offsets;
	Color color;
	float radius = 0.0f;
	glm::vec2 dir = glm::vec2(0.0f);
	std::pair<float, float> 
		scaleRange = { 0.0f, 0.0f },
		speedRange = { 0.0f, 0.0f },
		lifetimeRange = { 1.0f, 1.0f };
	float addParticleInterval = 1.0f;
	float addParticleTimer = 0.0f;
	float z = 0.0f;
	void addTrail(ParticleList &particles, glm::vec2 pos, float rotation, int count, float dt);
};
