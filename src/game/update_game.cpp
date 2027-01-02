#include "game.hpp"
#include "app.hpp"
#include "bomb.hpp"
#include "audio.hpp"
#include "gui.hpp"

constexpr float ICON_SCALE = 1.5f;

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

void Game::processInput(std::stack<LevelUpdate> &levelUpdates) {
	if(player.isDead())
		return;

	// DEBUG KEYS
#ifdef DEBUG
	if(getKeyInputState(GLFW_KEY_F1) == JUST_PRESSED)
		player.setGooBarValue(1.0f); // Fill up the goo bar	
	if(getKeyInputState(GLFW_KEY_F2) == JUST_PRESSED) {
		// Teleport the player to the teleporter
		int px = 0, py = 0;
		for(int x = level.getLeftX(); x <= level.getRightX(); x++) {
			for(int y = level.getBottomY(); y <= level.getTopY(); y++) {
				if(level.getFloorTile(x, y).tileId == tile("inactive_teleporter").tileId
					|| level.getFloorTile(x, y).tileId == tile("teleporter").tileId) {
					px = x;
					py = y;
					break;
				}
			}
		}
		player.x = px;
		player.y = py;
		level.updateDistToPlayerMap(player.x, player.y, MAX_PLAYER_DIST_DEPTH);
		level.discoverTiles(player.x, player.y, DISCOVER_RADIUS);
	}
	// Skip to the next ojective
	if(getKeyInputState(GLFW_KEY_F3) == JUST_PRESSED)
		currentObjective.nextObjective();
#endif

	// Interact with tiles
	if(getKeyInputState(GLFW_KEY_Z) == JUST_PRESSED) {
		uint16_t playerTile = level.getFloorTile(player.x, player.y).tileId;
		uint16_t aboveTile = level.getWallTile(player.x, player.y + 1).tileId;
		if(playerTile == tile("teleporter").tileId) {
			// Can teleport
			if(level.lobby || currentObjective.goal == GameObjective::ESCAPE) {
				SNDSRC->playid("laser");
				// Reset the player's goo bar
				player.setGooBarValue(0.0f);
				initLevel("cave");
				hud.setTransition(1.0f);
				currentLevel++;
			}
			else if(currentObjective.goal == GameObjective::POWER_UP_TELEPORTER) {
				// Power up the teleporter
				if(player.getGooBarProgress() == 1.0f) {
					SNDSRC->playid("zap");
					player.setGooBarValue(0.0f);
					currentObjective.data.teleporterCharges++;
				}
			}	
			return;
		}
		else if(aboveTile == tile("computer").tileId || aboveTile == tile("computer_2").tileId) {
			// Advance the computer dialog
			char dialogKey[32];
			snprintf(dialogKey, 31, "computer_%d", currentDialog + 1); 
			if(gui::textExists(dialogKey)) {
				LevelUpdate update 
					= LevelUpdate(player.x, player.y + 1, LevelUpdateType::TRANSFORM_WALL);
				// Update to another frame of the computer tile
				if(aboveTile == tile("computer").tileId)
					update.newTile = tile("computer_2");
				else
					update.newTile = tile("computer");
				levelUpdates.push(update);
				SNDSRC->playid("zap");
				currentDialog++;
			}
			return;
		}
		else if(playerTile == tile("inactive_teleporter").tileId) {
			LevelUpdate update 
					= LevelUpdate(player.x, player.y, LevelUpdateType::TRANSFORM_FLOOR);
			update.newTile = tile("teleporter");
			levelUpdates.push(update);
			SNDSRC->playid("zap");
			SNDSRC->playid("alarm");
			currentObjective.nextObjective();
			hud.showEnemyWaveWarningTime = 10.0f;
			waveTimer = 5.0f;
			// Destroy all purple energy tiles
			for(int x = level.getLeftX(); x <= level.getRightX(); x++) {
				for(int y = level.getBottomY(); y <= level.getTopY(); y++) {
					if(level.getWallTile(x, y).tileId != tile("purple_energy_block").tileId)
						continue;
					LevelUpdate destroy = LevelUpdate(x, y, LevelUpdateType::DESTROY);
					levelUpdates.push(destroy);
					SNDSRC->playid("dig", glm::vec3(x + 0.5f, y + 0.5f, 0.0f));
				}
			}
			return;
		}
	}

	// Drain the goo bar
	if(player.getGooBarProgress() == 1.0f && getKeyInputState(GLFW_KEY_Z) == JUST_PRESSED) {
		player.setGooBarValue(0.0f);
		player.gooBombCount++;
		hud.gooBombScale = ICON_SCALE;
	}

	// Place a goo bomb
	if(getKeyInputState(GLFW_KEY_C) == JUST_PRESSED && !level.lobby) {
		bool canPlaceBomb = player.gooBombCount > 0;
		for(const auto &enemy : enemies) {
			if(!canPlaceBomb)
				break;
			if(enemy->x == player.x && enemy->y == player.y)
				canPlaceBomb = false;
		}
		if(canPlaceBomb) {
			hud.gooBombScale = ICON_SCALE;
			enemies.push_back(std::make_unique<Bomb>(player.x, player.y));
			player.gooBombCount--;
		}
	}
}

void Game::updatePlayer(float dt) {
	player.update(dt);
	if(player.translationAnimationActive || player.isDead())
		return;

	// Move the player
	int prevx = player.x, prevy = player.y;
	movePlayer();
	int dirx = player.x - prevx,
		diry = player.y - prevy;
	if(dirx == 0 && diry == 0)
		return;

	bool canMove = true;

	// Make sure we aren't running into any pushed tiles
	for(int dx = -1; dx <= 1; dx++) {
		for(int dy = -1; dy <= 1; dy++) {
			std::pair<int, int> pos = { player.x + dx, player.y + dy };
			if(!level.getPushedTiles().count(pos))
				continue;	
			const PushedTile &pushedTile = level.getPushedTiles().at(pos);
			if(pushedTile.destinationX == player.x && pushedTile.destinationY == player.y)
				canMove = false;
		}
	}
	
	// Move enemies
	if(canMove) {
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
	}

	if(!canMove) {
		// Can't move, reset back to our previous position
		player.x = prevx;
		player.y = prevy;
	}
	else if(canMove && pushBlocks(prevx, prevy, player.x, player.y)) {
		// If we can move and push blocks, update the player's position
		player.activateTranslationAnimation(prevx, player.x, prevy, player.y);
		level.updateDistToPlayerMap(player.x, player.y, MAX_PLAYER_DIST_DEPTH);
		level.discoverTiles(player.x, player.y, DISCOVER_RADIUS);

		for(auto &item : items) {
			if(item == nullptr)
				continue;
			int prevGooCoins = player.gooCoins,
				prevBombs = player.gooBombCount;
			if(player.pickupItem(*item)) {
				item.reset();
				SNDSRC->playid("pickup");
			}

			if(prevBombs != player.gooBombCount)
				hud.gooBombScale = ICON_SCALE;
			if(prevGooCoins != player.gooCoins)
				hud.gooCoinScale = ICON_SCALE;
		}
	}
}

void Game::updateEnemies(float dt, std::stack<LevelUpdate> &levelUpdates) {
	std::set<std::pair<int, int>> enemyPositions;
	for(const auto &enemy : enemies)
		enemyPositions.insert({ enemy->x, enemy->y });	

	for(auto &enemy : enemies) {
		if(enemy == nullptr)
			continue;	

		// Enemy got squished
		if(enemy->isInsideTile(level) 
			&& !level.isBlocked(enemy->x, enemy->y) 
			&& !enemy->uncollide(level)
		) {
			enemy->applyDamage(1);
			if(enemy->isDead())
				enemy->canGiveGoo = true;
			else {
				// Break the block if we were not able to kill the enemy
				SNDSRC->playid("dig", glm::vec3(enemy->x, enemy->y, 0.0f));
				levelUpdates.push(LevelUpdate(enemy->x, enemy->y, LevelUpdateType::DESTROY));
				continue;
			}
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
				hud.gooCoinScale = ICON_SCALE;
			}
			enemy->squish(particles);
			enemy.reset();
			if(!player.isDead())
				enemiesKilled++;
			continue;
		}	

		enemy->update(dt);
		if(!enemy->isInsideTile(level) 
			&& !enemy->translationAnimationActive 
			&& enemy->moveEnemyTimer.update(dt)
		) {
			int prevx = enemy->x;
			int prevy = enemy->y;
			// Try pushing a block
			if(enemy->activatePushing(level)) {
				enemy->x += enemy->getDirX();
				enemy->y += enemy->getDirY();
				if(pushBlocks(prevx, prevy, enemy->x, enemy->y))
					enemy->activateTranslationAnimation(prevx, enemy->x, prevy, enemy->y);
				else {
					enemy->x = prevx;
					enemy->y = prevy;
				}
				continue;
			}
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
}

void Game::updateParticles(float dt) {
	for(auto &particle : particles) {
		if(particle == nullptr)
			continue;
		if(particle->finished()) {
			particle.reset();
			continue;
		}
		particle->update(dt);
	}
}

void Game::updateItems(float dt) {
	for(auto &item : items) {
		if(item == nullptr)
			continue;
		if(!level.getWallTile(item->x, item->y).isEmpty()) {
			item.reset();
			continue;
		}
		item->update(dt);
	}
}

void Game::update(float dt) {
	if(currentObjective.objectiveComplete())
		currentObjective.nextObjective();

	if(confirmMenu.visible) {
		gui::ConfirmationMenu::ConfirmAction action = confirmMenu.interact();
		if(gui::ConfirmationMenu::canEnd(action))
			confirmMenu.end(action);
		return;
	}

	setInteractText();

	// Pause the game
	if(getKeyInputState(GLFW_KEY_ESCAPE) == JUST_PRESSED && !hud.showSettings) {
		hud.selectedItem = 0;
		// Do not pause the game if the player is dead
		if(paused || !player.isDead()) {
			paused = !paused;
			if(paused)
				SNDSRC->pauseAll();
			else
				SNDSRC->unpauseAll();
		}
	}

	// Update the position we are currently listening audio from
	glm::vec3 playerListenPos = glm::vec3(player.getDisplayPos(), 0.0f);
	audio::updateListener(playerListenPos, glm::vec3(0.0f));
	
	if(paused) {
		gui::Menu pauseMenu = gui::generatePauseMenu();
		auto menuInteraction = gui::interactWithMenu(pauseMenu, hud.selectedItem);
		int newSelected = menuInteraction.first;
		std::string action = menuInteraction.second;
		if(hud.selectedItem != newSelected) {
			hud.selectedItem = newSelected;
			SNDSRC->playid("click");
		}
		if(!action.empty() && !hud.showSettings)
			SNDSRC->playid("click");
		if(action == "resume" && !hud.showSettings) {
			paused = false;
			SNDSRC->unpauseAll();
		}
		else if(action == "settings") {
			hud.showSettings = true;
			return;
		}
		else if(action == "end_run") {
			// Kill the player
			confirmMenu.show(gui::getText("end_run_confirm"));
			confirmMenu.confirmAction = [this]() {
				player.damage(player.getHealth());
				paused = false;
				hud.selectedItem = 0;
				player.explode(particles);
			};
			confirmMenu.denyAction = []() {};
		}
		hud.showSettings = false;
		return;
	}
	hud.showSettings = false;

	std::stack<LevelUpdate> levelUpdates;
	processInput(levelUpdates);	

	time += dt;
	if(!player.isDead() && !level.lobby) {
		gameTime += dt;
		currentObjective.update(dt);
	}

	bool playerCurrentlyDead = player.isDead();
	updatePlayer(dt);

	std::set<std::pair<int ,int>> chunkUpdateList;
	level.updatePushedTiles(dt, chunkUpdateList);

	updateEnemies(dt, levelUpdates);
	if(!level.getWallTile(player.x, player.y).isEmpty() && !player.isDead()) {
		SNDSRC->playid("dig", glm::vec3(player.getDisplayPos(), 0.0f));
		levelUpdates.push(LevelUpdate(player.x, player.y, LevelUpdateType::DESTROY));
	}
	auto updates = level.applyLevelUpdates(levelUpdates, chunkUpdateList, particles);
	for(const auto &update : updates) {
		// Drop items
		if(update.type == LevelUpdateType::DESTROY
			&& update.tileId == tile("goo_ore").tileId)
			items.push_back(std::make_unique<DroppedItem>("goo_coin", update.x, update.y));
	}
	updateParticles(dt);
	updateItems(dt);

	for(const auto &chunkpos : chunkUpdateList)
		chunksToUpdate.push(chunkpos);
	if(!chunkUpdateList.empty())
		level.updateDistToPlayerMap(player.x, player.y, MAX_PLAYER_DIST_DEPTH);

	camera.follow(dt, player.getDisplayPos());

	cleanupList(enemies);
	cleanupList(particles);
	cleanupList(items);

	// Spawn in new enemies
	spawnWave(dt);

	// The player just died
	if(!playerCurrentlyDead && player.isDead()) {
		hud.selectedItem = 0;
		player.explode(particles);
	}
}
