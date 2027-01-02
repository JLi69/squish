#include "game.hpp"
#include "app.hpp"
#include "gui.hpp"
#include "audio.hpp"
#include "random_utils.hpp"
#include "enemies/enemies.hpp"
#include "bomb.hpp"
#include <set>
#include <glm/gtc/matrix_transform.hpp>
#include <random>
#include <functional>

typedef std::function<GeneratedLevel(std::mt19937&)> LevelGenerator;

const std::map<std::string, LevelGenerator> levelGenerators = {
	{ "test", [](std::mt19937 &rng) { return genTestLevel(); } },
	{ "cave", [](std::mt19937 &rng) { return genCaveLevel(rng); } },
	{ "lobby", [](std::mt19937 &rng) { return genLobbyLevel(rng); } },
};

void Game::restart() {
	currentDialog = 0;

	std::random_device rd;
	unsigned int seed = rd();
	levelGenRand.seed(seed);
	fprintf(stderr, "Seed: %u.\n", seed);

	player = Player(0, 0);
	paused = false;
	clearVaos();
	hud = HudData();
	interactText = "";

	// Clear the enemies
	for(auto &enemy : enemies)
		enemy.reset();
	enemies.clear();
	// Clear all particles
	for(auto &particle : particles)
		particle.reset();
	particles.clear();
	// Clear all items
	for(auto &item : items)
		item.reset();
	items.clear();

	// Reset the camera position
	camera.pos = player.getDisplayPos();

	gameTime = 0.0f;
	currentLevel = 0;
	enemiesKilled = 0;
	currentObjective.reset();
}

void Game::loadFromGeneratedLevel(GeneratedLevel &genLevel) {
	level = genLevel.level;
	// Clear the enemies
	for(auto &enemy : enemies)
		enemy.reset();
	enemies.clear();
	enemies = std::move(genLevel.enemies);
	// Clear all particles
	for(auto &particle : particles)
		particle.reset();
	// Clear all items
	for(auto &item : items)
		item.reset();
	items.clear();
	particles.clear();
	level.updateDistToPlayerMap(player.x, player.y, MAX_PLAYER_DIST_DEPTH);
	player.x = genLevel.playerx;
	player.y = genLevel.playery;
	camera.pos = player.getDisplayPos();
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

void Game::initLevel(const std::string &type) {	
	LevelGenerator generator = levelGenerators.at(type);
	GeneratedLevel genLevel = generator(levelGenRand);
	loadFromGeneratedLevel(genLevel);
	level.discoverTiles(player.x, player.y, DISCOVER_RADIUS);
	currentObjective.reset();
	waveWeights = genLevel.waveWeights;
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
		// Make sure that we are not pushing a block into another block
		for(int dx = -1; dx <= 1; dx++) {
			for(int dy = -1; dy <= 1; dy++) {
				std::pair<int, int> pos = { x + dirx + dx, y + diry + dy };
				if(!level.getPushedTiles().count(pos))
					continue;
				const PushedTile &pushed = level.getPushedTiles().at(pos);
				if(pushed.destinationX == x + dirx && pushed.destinationY == y + diry) {
					x = prevx;
					y = prevy;
					return false;
				}
			}
		}

		// Check if we can push enemies
		for(const auto &enemy : enemies) {
			if(enemy == nullptr)
				continue;
			if(enemy->x == x + dirx && enemy->y == y + diry && !enemy->canPushEnemy) {
				int pushedX = enemy->x + dirx;
				int pushedY = enemy->y + diry;
				if(level.getWallTile(pushedX, pushedY).isEmpty()) {
					x = prevx;
					y = prevy;
					return false;
				}
			}
		}

		// Push player
		if(player.x == x + dirx && player.y == y + diry) {
			if(player.translationAnimationActive)
				return false;
			int prevPlayerX = player.x;
			int prevPlayerY = player.y;
			player.x += dirx;
			player.y += diry;
			if(!level.getWallTile(player.x, player.y).isEmpty()) {
				player.x = prevPlayerX;
				player.y = prevPlayerY;
				// Kill the player if crushed inside another tile
				player.damage(2);
			}
			else {
				player.activateTranslationAnimation(prevPlayerX, player.x, prevPlayerY, player.y);
				level.discoverTiles(player.x, player.y, DISCOVER_RADIUS);
			}
		}

		// Push enemies
		for(auto &enemy : enemies) {
			if(enemy == nullptr)
				continue;
			if(enemy->x == x + dirx && enemy->y == y + diry)
				enemy->setDir(dirx, diry);
		}

		// Push items
		for(auto &item : items) {
			if(item == nullptr)
				continue;
			if(item->x == x + dirx && item->y == y + diry) {
				item->activateTranslationAnimation(item->x, item->x + dirx, item->y, item->y + diry);
				item->x += dirx;
				item->y += diry;
			}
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

const GameObjective &Game::getObjective() {
	return currentObjective;
}

EnemyList &Game::getEnemies() {
	return enemies;
}

ParticleList &Game::getParticles() {
	return particles;
}

ItemList &Game::getItems() {
	return items;
}

float Game::getTime() const {
	return time;
}

float Game::getGameTime() const {
	return gameTime;
}

int Game::calculateScore() const {
	int levelScore = std::max(currentLevel - 1, 0) * 50;
	int enemiesScore = enemiesKilled * 5;
	int gooCoinScore = player.gooCoins * 10;
	return levelScore + enemiesScore + gooCoinScore;
}

bool Game::getPaused() const {
	return paused;
}

std::pair<std::string, Color> Game::getInteractText() const {
	return { interactText, interactTextColor };
}

void Game::setInteractText() {
	interactTextColor = colors::WHITE;
	if(hud.showEnemyWaveWarningTime > 0.0f) {
		if(hud.showEnemyWaveWarningTime > 4.0f) {
			interactText = gui::getText("wave_incoming");
			interactTextColor = colors::RED;
		}
		else if(hud.showEnemyWaveWarningTime > 2.0f)
			interactText = gui::getText("wave_tutorial_1");
		else
			interactText = gui::getText("wave_tutorial_2");
		return;
	}

	uint16_t playerTile = level.getFloorTile(player.x, player.y).tileId;
	if(playerTile == tile("teleporter").tileId) {
		if(level.lobby || currentObjective.goal == GameObjective::ESCAPE)
			interactText = gui::getText("use_teleporter");
		else if(currentObjective.goal == GameObjective::POWER_UP_TELEPORTER) {
			if(player.getGooBarProgress() < 1.0f)
				interactText = gui::getText("no_goo");
			else
				interactText = gui::getText("power_up_teleporter");
			char text[256];
			float charges = float(currentObjective.data.teleporterCharges);
			float required = float(currentObjective.TELEPORTER_CHARGES_REQUIRED);
			snprintf(
				text, 255,
				gui::getText("energy_label").c_str(),
				int(charges / required * 100.0f)
			);
			interactText += " " + std::string(text);
		}
		else if(currentObjective.goal == GameObjective::SURVIVE) {
			char text[256];
			snprintf(
				text, 255,
				gui::getText("survive_teleporter").c_str(),
				int(std::round(currentObjective.data.timeLeft))
			);
			interactText = std::string(text);
		}
		return;
	}

	if(playerTile == tile("inactive_teleporter").tileId) {
		interactText = gui::getText("activate_teleporter");
		return;
	}

	uint16_t aboveTile = level.getWallTile(player.x, player.y + 1).tileId;
	if(aboveTile == tile("computer").tileId || aboveTile == tile("computer_2").tileId) {
		char dialogKey[32];
		snprintf(dialogKey, 31, "computer_%d", currentDialog); 
		interactText = gui::getText(dialogKey);
		return;
	}
	
	if(player.getGooBarProgress() >= 1.0f) {
		interactTextColor = colors::GREEN;
		interactText = gui::getText("goo_bar_full");
		return;
	}
	
	if(!interactText.empty())
		interactText = "";
}

void Game::clearVaos() {
	for(auto &pair : tileVaos) {
		gfx::Vao &vao = pair.second;
		gfx::destroyVao(vao);
	}
	tileVaos.clear();
}

void Game::spawnEnemy(std::unique_ptr<Enemy> enemy) {
	// Set the enemy's alpha to be 0 so that we have a spawn in animation
	enemy->sprite.multColor.a = 0.0f;
	// Play a spawn in sound effect
	SNDSRC->playid("laser", glm::vec3(enemy->getDisplayPos(), 0.0f), 1.0f);
	enemies.push_back(std::move(enemy));
}

static std::pair<int, int> getRandLocation(std::vector<std::pair<int, int>> &locations) {
	if(locations.empty())
		return { 0, 0 };
	int index = rand() % locations.size();
	std::pair<int, int> position = locations.at(index);
	locations.at(index) = locations.at(locations.size() - 1);
	locations.pop_back();
	return position;
}

void Game::spawnWave(float dt) {
	if(player.isDead())
		return;
	if(waveWeights.empty())
		return;
	if(currentObjective.goal == GameObjective::FIND_TELEPORTER)
		return;

	waveTimer -= dt;
	if(waveTimer > 0.0f)
		return;
	waveTimer = randf_range(12.0f, 16.0f);
	if(currentObjective.goal == GameObjective::SURVIVE
		|| currentObjective.goal == GameObjective::ESCAPE)
		waveTimer *= 0.75f;
	int count = rand() % 3 + 2; // Spawn between 2 and 4 enemies
	waveTimer += std::max(0.0f, float(count) - 2.0f);
	
	std::set<std::pair<int, int>> enemyPositions;
	for(const auto &enemy : enemies)
		enemyPositions.insert({ enemy->x, enemy->y });

	// Find the locations that we can spawn enemies in
	std::vector<std::pair<int, int>> locations, tooClose;
	int locationCount = 0, occupiedSpaces = 0;
	for(int x = player.x - MAX_PLAYER_DIST_DEPTH; x <= player.x + MAX_PLAYER_DIST_DEPTH; x++) {
		for(int y = player.y - MAX_PLAYER_DIST_DEPTH; y <= player.y + MAX_PLAYER_DIST_DEPTH; y++) {
			float dist = level.getDistToPlayer(x, y);
			if(!level.getWallTile(x, y).isEmpty())
				continue;
			if(dist >= float(MAX_PLAYER_DIST_DEPTH))
				continue;
			if(player.x == x && player.y == y)
				continue;	
			locationCount++;
			if(enemyPositions.count({ x, y })) {
				occupiedSpaces++;
				continue;
			}
			// Do not spawn enemies too close to the player
			if(dist <= 4.0f) {
				tooClose.push_back({ x, y });
				continue;
			}
			locations.push_back({ x, y });
		}
	}

	if(occupiedSpaces * 12 > locationCount)
		return;

	// If there are no locations far away to spawn an enemy, spawn one
	// closer to the player than normally allowed
	if(locations.empty() && !tooClose.empty()) {
		for(int i = 0; i < count; i++) {
			if(tooClose.empty())
				break;
			auto randEnemy = getRandEnemy(waveWeights, rand());
			auto position = getRandLocation(tooClose);
			auto enemy = randEnemy(position.first, position.second);
			// Double the health of about 1 in 2 enemies in the survive/escape phases
			if(currentObjective.goal == GameObjective::SURVIVE
				|| currentObjective.goal == GameObjective::ESCAPE) {
				if(rand() % 2 == 0) {
					enemy->maxHealth *= 2;
					enemy->health *= 2;
				}
			}
			spawnEnemy(std::move(enemy));
		}

		return;
	}

	// No place to spawn any enemies, just drop a goo bomb on top of the player
	if(locationCount == 0) {
		spawnEnemy(std::make_unique<Bomb>(player.x, player.y));
		return;
	}

	for(int i = 0; i < count; i++) {
		if(locations.empty())
			break;
		auto randEnemy = getRandEnemy(waveWeights, rand());
		auto position = getRandLocation(locations);
		auto enemy = randEnemy(position.first, position.second);
		// Double the health of about 1 in 2 enemies in the survive/escape phases
		if(currentObjective.goal == GameObjective::SURVIVE
			|| currentObjective.goal == GameObjective::ESCAPE) {
			if(rand() % 2 == 0) {
				enemy->maxHealth *= 2;
				enemy->health *= 2;
			}
		}
		spawnEnemy(std::move(enemy));
	}
}

void Game::setCurrentLevel(int level) {
	currentLevel = level;
}

void GameObjective::reset() {
	goal = FIND_TELEPORTER;
	data.teleporterCharges = 0;
}

bool GameObjective::objectiveComplete() const {
	switch(goal) {
	case FIND_TELEPORTER:
		return false;
	case POWER_UP_TELEPORTER:
		return data.teleporterCharges >= TELEPORTER_CHARGES_REQUIRED;
	case SURVIVE:
		return data.timeLeft <= 0.0f;
	case ESCAPE:
		return false;
	}
	return false;
}

void GameObjective::nextObjective() {
	switch(goal) {
	case FIND_TELEPORTER:
		goal = POWER_UP_TELEPORTER;
		data.teleporterCharges = 0;
		break;
	case POWER_UP_TELEPORTER:
		goal = SURVIVE;
		data.timeLeft = SURVIVE_TIME;
		break;
	case SURVIVE:
		goal = ESCAPE;
		break;
	default:
		break;
	}
}

std::string GameObjective::getText() const {
	static char text[512];
	switch(goal) {
	case FIND_TELEPORTER:
		return gui::getText("find_teleporter");
	case POWER_UP_TELEPORTER:
		snprintf(
			text, 511,
			gui::getText("charge_teleporter").c_str(), 
			data.teleporterCharges, TELEPORTER_CHARGES_REQUIRED
		);
		return std::string(text);
	case SURVIVE:
		snprintf(
			text, 511,
			gui::getText("survive_objective").c_str(), 
			int(std::round(data.timeLeft))
		);
		return std::string(text);
	case ESCAPE:
		return gui::getText("escape_objective");
	}
	return "";
}

void GameObjective::update(float dt) {
	if(goal != SURVIVE)
		return;
	data.timeLeft = std::max(data.timeLeft - dt, 0.0f);
}
