#pragma once

#include "level.hpp"
#include "enemies/enemies.hpp"
#include <memory>
#include <random>

struct GeneratedLevel {
	Level level = Level(0, 0, 1, 1);
	std::vector<std::unique_ptr<Enemy>> enemies;
	EnemySpawnWeights waveWeights;
	int playerx = 0, playery = 0;
	void spawnEnemy(std::unique_ptr<Enemy> enemy);
};

struct Room {
	int x, y;
	int halfw, halfh;
	bool exitRoom = false;
	Room(int posX, int posY, int halfWidth, int halfHeight);
	bool contains(int px, int py) const;
	bool intersects(const Room &other) const;
};

void createRoom(Level &level, Room room, const std::string &wallTile);

// For debug purposes: generates test level
GeneratedLevel genTestLevel();
// Generates the lobby level that the player starts out in
GeneratedLevel genLobbyLevel(std::mt19937 &levelGenRand);
// Generates a cave level
GeneratedLevel genCaveLevel(std::mt19937 &levelGenRand);
