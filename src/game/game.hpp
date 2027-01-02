#pragma once

#include <stack>
#include <glm/glm.hpp>
#include "level.hpp"
#include "enemies/enemies.hpp"
#include "tilemap_gfx.hpp"
#include "generate_level.hpp"
#include "player.hpp"
#include "particles.hpp"
#include "dropped_item.hpp"
#include "gui.hpp"

const int MAX_PLAYER_DIST_DEPTH = 16;

struct Camera2D {
	const float MIN_FOLLOW_DIST = 0.05f;
	glm::vec2 pos = glm::vec2(0.0f);
	float zoom = 1.0f;
	float followSpeed = 6.0f;
	glm::mat4 getMat() const;
	void follow(float dt, glm::vec2 followPos);
};

struct HudData {
	bool showSettings = false;
	float displayGooBarProgress = 0.0f;
	float gooBombScale = 1.0f;
	float gooCoinScale = 1.0f;
	float gooCoinDisplayNum = 0.0f;
	float transitionLength = 0.0f;
	float transitionTimer = 0.0f;
	float showGooBarLabelTime = 0.0f;
	float showEnemyWaveWarningTime = 0.0f;
	int selectedItem = 0;
	void setTransition(float length);
	// Returns a value between 0.0 and 1.0
	float getTransition() const;
	void updateDisplayGooBar(float dt, float gooBarProgress);
	void updateGooCoinDisplay(float dt, unsigned int gooCoinCount);
};

struct GameObjective {
	enum {
		FIND_TELEPORTER,
		POWER_UP_TELEPORTER,
		SURVIVE,
		ESCAPE,
	} goal = FIND_TELEPORTER;
	
	const float SURVIVE_TIME = 60.0f;
	const int TELEPORTER_CHARGES_REQUIRED = 3;

	union {
		int teleporterCharges = 0;
		float timeLeft;
	} data;

	void reset();
	std::string getText() const;
	void nextObjective();
	bool objectiveComplete() const;
	void update(float dt);
};

class Game {
	bool paused = false;
	float time = 0.0f, gameTime = 0.0f;
	
	Level level = Level(-8, -8, 8, 8);	
	EnemyList enemies;
	ParticleList particles;
	ItemList items;
	Player player = Player(0, 0);
	
	GameObjective currentObjective;
	
	TileVaos tileVaos;
	Camera2D camera = Camera2D();
	
	std::string interactText = "";
	Color interactTextColor = colors::WHITE;
	
	std::mt19937 levelGenRand;
	int currentDialog = 0;
	int currentLevel = 0, enemiesKilled = 0;

	void movePlayer();
	// Returns true if a block was able to be succesfully pushed
	bool pushBlocks(int prevx, int prevy, int &x, int &y);

	void processInput(std::stack<LevelUpdate> &levelUpdates);
	void updatePlayer(float dt);
	void updateEnemies(float dt, std::stack<LevelUpdate> &levelUpdates);
	void updateParticles(float dt);
	void updateItems(float dt);

	void setInteractText();

	float waveTimer = 0.0f;
	EnemySpawnWeights waveWeights;
	void spawnWave(float dt);
	void spawnEnemy(std::unique_ptr<Enemy> enemy);

	std::stack<std::pair<int, int>> chunksToUpdate;
public:
	HudData hud;
	gui::ConfirmationMenu confirmMenu;

	void restart();

	Level &getLevel();
	Player &getPlayer();
	const TileVaos &getTileVaos() const;
	void initLevel(const std::string &type);

	void update(float dt);
	void updateHud(float dt);
	void updateChunkVaos();

	void setCurrentLevel(int level);

	Camera2D &getCamera();
	const GameObjective &getObjective();

	EnemyList &getEnemies();
	ParticleList &getParticles();
	ItemList &getItems();

	void loadFromGeneratedLevel(GeneratedLevel &genLevel);
	float getTime() const;
	float getGameTime() const;
	int calculateScore() const;
	bool getPaused() const;
	std::pair<std::string, Color> getInteractText() const;

	void clearVaos();
};

bool canPush(const Level &level, int x, int y, int dirx, int diry);
