#include "game.hpp"
#include "app.hpp"
#include "bomb.hpp"
#include <set>
#include <glm/gtc/matrix_transform.hpp>
#include <random>
#include "audio.hpp"

const int MAX_PLAYER_DIST_DEPTH = 16;

// Remove nullptr instances from a vector of unique_ptrs, stop when maxRemove
// items are removed. However, if maxRemove is negative, remove all nullptr
// instances.
template<typename T>
static unsigned int cleanupList(std::vector<std::unique_ptr<T>> &list, unsigned int maxRemove = 32) {
	unsigned int removed = 0;
	while(removed < maxRemove || maxRemove < 0) {
		int index = -1;
		for(int i = 0; i < list.size(); i++) {
			if(list.at(i) == nullptr) {
				index = i;
				break;
			}
		}
		if(index < 0)
			break;
		list.at(index) = std::move(list.at(list.size() - 1));
		list.pop_back();
		removed++;
	}
	return removed;
}

void Game::loadFromGeneratedLevel(GeneratedLevel &genLevel) {
	level = genLevel.level;
	enemies = std::move(genLevel.enemies);
	level.updateDistToPlayerMap(player.x, player.y, MAX_PLAYER_DIST_DEPTH);
}

glm::mat4 Camera2D::getMat() const {
	glm::mat4 camMat = glm::mat4(1.0f);
	camMat = glm::scale(camMat, glm::vec3(zoom));
	camMat = glm::translate(camMat, glm::vec3(-pos, 0.0f));
	return camMat;
}

void Camera2D::follow(float dt, glm::vec2 followPos) {
	float dist = glm::length(followPos - pos);
	if(dist < MIN_FOLLOW_DIST)
		return;
	glm::vec2 dir = glm::normalize(followPos - pos);
	pos += dir * std::min(dt * followSpeed * dist, dist);
}

Level &Game::getLevel() {
	return level;
}

Player &Game::getPlayer() {
	return player;
}

void Game::initTestLevel() {
	player = Player(0, 0);
	GeneratedLevel genLevel = genTestLevel();
	loadFromGeneratedLevel(genLevel);
	tileVaos = getTileMapVaos(level);
}

void Game::initCaveLevel() {
	player = Player(0, 0);
	std::random_device rd;
	unsigned int seed = rd();
	std::mt19937 levelGenRand;
	levelGenRand.seed(seed);
	fprintf(stderr, "Generating cave level with seed: %u.\n", seed);
	GeneratedLevel genLevel = genCaveLevel(levelGenRand);
	loadFromGeneratedLevel(genLevel);
	tileVaos = getTileMapVaos(level);
}

void Game::movePlayer() {
	int dx = 0,
		dy = 0;
	// Move the player
	// First attempt to move the player up/down
	if(getKeyInputState(GLFW_KEY_UP) == JUST_PRESSED)
		dy++;
	if(getKeyInputState(GLFW_KEY_DOWN) == JUST_PRESSED)
		dy--;
	// Check if the player can even move in that direction
	// (can push a block or the tile the player is moving into is just empty)
	Tile aboveTile = level.getWallTile(player.x, player.y + dy);
	if(!canPush(level, player.x, player.y + dy, dx, dy) && !aboveTile.isEmpty())
		dy = 0; // Set the y direction to be 0 if it is not possible
	// If the player did not move in the y direction or can not move in the
	// y direction, try checking if the player is moving in the x direction
	if(dy == 0) {
		if(getKeyInputState(GLFW_KEY_RIGHT) == JUST_PRESSED)
			dx++;
		if(getKeyInputState(GLFW_KEY_LEFT) == JUST_PRESSED)
			dx--;
	}

	// Flip the player to face the direction they are moving in
	if(dx < 0)
		player.sprite.flip = true;
	else if(dx > 0)
		player.sprite.flip = false;

	// Move
	player.x += dx;
	player.y += dy;
}

bool Game::pushBlocks(int prevx, int prevy, int &x, int &y) {
	int dirx = x - prevx, 
		diry = y - prevy;
	if(dirx == 0 && diry == 0)
		return false;
	if(canPush(level, x, y, dirx, diry) && !level.isBlocked(x, y)) {
		for(const auto &enemy : enemies) {
			if(enemy == nullptr)
				continue;
			if(enemy->x == x + dirx && enemy->y == y + diry && !enemy->canPush) {
				int pushedX = enemy->x + dirx;
				int pushedY = enemy->y + diry;
				if(level.getWallTile(pushedX, pushedY).isEmpty()) {
					x = prevx;
					y = prevy;
					return false;
				}
			}
		}

		for(auto &enemy : enemies) {
			if(enemy == nullptr)
				continue;
			if(enemy->x == x + dirx && enemy->y == y + diry)
				enemy->setDir(dirx, diry);
		}

		Tile tile = level.getWallTile(x, y);
		level.addPushedBlock(x, y, dirx, diry, level.getWallTile(x, y));
		level.setWallTile(x, y, Tile());
		
		// Mark which tile map vaos should be updated
		std::set<std::pair<int, int>> toUpdate;
		for(int dx = -1; dx <= 1; dx++) {
			for(int dy = -1; dy <= 1; dy++) {
				int chunkx = tileToChunkCoord(x + dx * 3);
				int chunky = tileToChunkCoord(y + dy * 3);
				toUpdate.insert({ chunkx, chunky });

				chunkx = tileToChunkCoord(x + dirx + dx * 3);
				chunky = tileToChunkCoord(y + diry + dy * 3);
				toUpdate.insert({ chunkx, chunky });
			}
		}	
		
		for(const auto &chunk : toUpdate)
			chunksToUpdate.push(chunk);
	}
	else if(!level.getWallTile(x, y).isEmpty()) {
		x = prevx;
		y = prevy;	
		return false;
	}

	return true;
}

void Game::update(float dt) {
	if(getKeyInputState(GLFW_KEY_ESCAPE) == JUST_PRESSED) {
		paused = !paused;
		if(paused)
			SNDSRC->pauseAll();
		else
			SNDSRC->unpauseAll();
	}

	glm::vec3 playerListenPos = glm::vec3(
		player.translateX.value(),
		player.translateY.value(),
		0.0f
	);
	audio::updateListener(playerListenPos, glm::vec3(0.0f, 0.0f, 0.0f));

	if(paused)
		return;

	// Drain the goo bar
	if(player.getGooBarProgress() == 1.0f && getKeyInputState(GLFW_KEY_Z) == JUST_PRESSED) {
		player.setGooBarValue(0.0f);
		player.gooBombCount++;
		hud.gooBombScale = 1.5f;
	}

	// Place a goo bomb
	if(getKeyInputState(GLFW_KEY_C) == JUST_PRESSED) {
		bool canPlaceBomb = player.gooBombCount > 0;
		for(const auto &enemy : enemies) {
			if(!canPlaceBomb)
				break;
			if(enemy->x == player.x && enemy->y == player.y)
				canPlaceBomb = false;
		}
		if(canPlaceBomb) {
			hud.gooBombScale = 1.5f;
			enemies.push_back(std::make_unique<Bomb>(player.x, player.y));
			player.gooBombCount--;
		}
	}

	time += dt;

	bool playerCurrentlyDead = player.isDead();
	player.update(dt);
	// Update player
	if(!player.translationAnimationActive && !player.isDead()) {
		int prevx = player.x, prevy = player.y;
		movePlayer();
		int dirx = player.x - prevx,
			diry = player.y - prevy;
		bool canMove = true;
		for(auto &enemy : enemies) {
			if(enemy == nullptr)
				continue;
			if(enemy->attackAnimationActive) {
				canMove = false;
				continue;
			}
			if(enemy->x == player.x && enemy->y == player.y) {
				enemy->setDir(dirx, diry);
				enemy->moveEnemy(level);
				if(enemy->x == player.x && enemy->y == player.y)
					canMove = false;
			}
		}

		if(!canMove) {
			player.x = prevx;
			player.y = prevy;
		}

		if(canMove && pushBlocks(prevx, prevy, player.x, player.y)) {
			player.activateTranslationAnimation(prevx, player.x, prevy, player.y);
			level.updateDistToPlayerMap(player.x, player.y, MAX_PLAYER_DIST_DEPTH);
		}
	}
	std::set<std::pair<int ,int>> chunkUpdateList;
	level.updatePushedTiles(dt, chunkUpdateList);	

	std::set<std::pair<int, int>> enemyPositions;
	for(const auto &enemy : enemies)
		enemyPositions.insert({ enemy->x, enemy->y });

	std::stack<LevelUpdate> levelUpdates;
	for(auto &enemy : enemies) {
		if(enemy == nullptr)
			continue;	

		// Enemy got squished
		if(enemy->isInsideTile(level) && !enemy->uncollide(level)) {
			enemy->health = 0;
			enemy->canGiveGoo = true;
			SNDSRC->playid("splat", glm::vec3(enemy->x, enemy->y, 0.0f));
		}

		enemy->interactWithEnemies(enemies);
		enemy->interactWithPlayer(player);
		enemy->interactWithLevel(level, levelUpdates);

		if(enemy->isDead()) {
			// Update the goo bar
			player.setGooBarValue(player.getGooBarProgress() + enemy->getGooAmt());
			if(player.getGooBarProgress() > 0.99f)
				player.setGooBarValue(1.0f);
			unsigned int gooCoinCount = enemy->getGooCoins();
			if(gooCoinCount > 0) {
				player.gooCoins += gooCoinCount;
				hud.gooCoinScale = 1.5f;
			}
			enemy->squish(particles);
			enemy.reset();
			continue;
		}

		enemy->update(dt);
		if(!enemy->isInsideTile(level) 
			&& !enemy->translationAnimationActive 
			&& enemy->moveEnemyTimer.update(dt)
		) {
			int prevx = enemy->x;
			int prevy = enemy->y;
			enemy->moveEnemy(level);
			enemy->updateCurrentStep();
			bool undoMove = enemy->isInsideTile(level)
				|| enemyPositions.count({ enemy->x, enemy->y })
				|| (enemy->x == player.x && enemy->y == player.y);
			if(undoMove) {
				enemy->translationAnimationActive = false;
				enemy->x = prevx;
				enemy->y = prevy;
			}
			else
				enemyPositions.insert({ enemy->x, enemy->y });
		}
		enemy->updateDir(level, player);

		if(!enemy->attackAnimationActive 
			&& enemy->attackTimer.update(dt) 
			&& enemy->canAttackPlayer(player)
		)
			enemy->attackPlayer(player);
	}

	for(auto &particle : particles) {
		if(particle == nullptr)
			continue;
		if(particle->finished()) {
			particle.reset();
			continue;
		}
		particle->update(dt);
	}

	level.applyLevelUpdates(levelUpdates, chunkUpdateList, particles);

	for(const auto &chunkpos : chunkUpdateList)
		chunksToUpdate.push(chunkpos);
	if(!chunkUpdateList.empty())
		level.updateDistToPlayerMap(player.x, player.y, MAX_PLAYER_DIST_DEPTH);

	camera.follow(dt, player.getDisplayPos());

	cleanupList(enemies);
	cleanupList(particles);

	// The player just died
	if(!playerCurrentlyDead && player.isDead())
		player.explode(particles);
}

void Game::updateChunkVaos() {
	std::set<std::pair<int, int>> updated;
	while(!chunksToUpdate.empty()) {
		std::pair<int, int> top = chunksToUpdate.top();
		// Skip over any chunks that we already updated
		if(updated.count(top)) {
			chunksToUpdate.pop();
			continue;
		}
		int chunkx = top.first, 
			chunky = top.second;
		updateTileMapVaos(tileVaos, level, chunkx, chunky);
		chunksToUpdate.pop();
		updated.insert(top);
	}
}

bool canPush(const Level &level, int x, int y, int dirx, int diry) {
	if(level.isBlocked(x + dirx, y + diry) || level.isBlocked(x, y))
		return false;
	if(!level.getWallTile(x, y).canPush)
		return false;
	if(!level.getWallTile(x + dirx, y + diry).isEmpty())
		return false;
	return true;
}

const TileVaos &Game::getTileVaos() const {
	return tileVaos;
}

Camera2D &Game::getCamera() {
	return camera;
}

EnemyList &Game::getEnemies() {
	return enemies;
}

ParticleList &Game::getParticles() {
	return particles;
}

float Game::getTime() const {
	return time;
}

bool Game::getPaused() const {
	return paused;
}
