#include <cstdlib>
#include <cstring>
#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include "gfx.hpp"
#include "app.hpp"
#include "assets.hpp"
#include "display.hpp"
#include "game.hpp"
#include "audio.hpp"
#include "gui.hpp"
#include "game_screens.hpp"
#include "settings.hpp"

enum EndScreenAction {
	QUICK_RESTART,
	LOBBY,
	GO_TO_MAIN_MENU,
	NONE
};

void hud(Game &game, int w, int h) {
	const Player &player = game.getPlayer();
	float currentTime = game.getTime();

	if(player.isDead())
		return;

	int health = player.getHealth(), maxHealth = player.getMaxHealth();
	gui::displayHearts(w, h, health, maxHealth, currentTime);
	gui::displayGooBar(w, h, game.hud.displayGooBarProgress, currentTime);

	Transform iconTransform, digitTransform;
	const glm::vec2 digitScale = glm::vec2(9.0f, 16.0f) * 2.0f;

	// Display goo bomb counter
	// Icon
	glm::vec2 iconPos = gui::getTopLeft(w, h) + glm::vec2(4.0f, -50.0f);
	iconTransform = Transform(iconPos, glm::vec2(56.0f), -20.0f);
	iconTransform.scale *= game.hud.gooBombScale;
	selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(0.0f));
	displayIcon("goo_bomb_icon", iconTransform);
	// Number
	digitTransform = Transform(iconPos + glm::vec2(35.0f, -4.0f), digitScale);
	displayUint(digitTransform, colors::WHITE, player.gooBombCount);

	// Display goo coin counter
	// Icon
	iconPos = gui::getTopLeft(w, h) + glm::vec2(2.0f, -110.0f);
	iconTransform = Transform(iconPos, glm::vec2(40.0f));
	iconTransform.scale *= game.hud.gooCoinScale;
	selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(0.0f));
	displayIcon("goo_coin", iconTransform);
	// Number
	digitTransform = Transform(iconPos + glm::vec2(38.0f, 0.0f), digitScale);
	displayUint(digitTransform, colors::WHITE, int(game.hud.gooCoinDisplayNum));
}

void display(Game &game, int w, int h) {
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	Camera2D &camera = game.getCamera();
	glm::mat4 camMat = camera.getMat();
	glm::mat4 windowMat = calculateWindowMat(w, h, DEFAULT_ZOOM);
	glm::mat4 windowCamMat = windowMat * camMat;

	// Display level
	setupShaderCam("tile_shader", w, h, DEFAULT_ZOOM, camMat);
	displayLevel(game.getTileVaos(), windowCamMat);

	// Display pushed blocks	
	TEXTURES->bindTexture("tiles", GL_TEXTURE0);
	ShaderProgram &tileShader = SHADERS->getShader("tile_shader");
	tileShader.uniformVec2("textureScale", glm::vec2(16.0f, 16.0f));
	float topy = game.getLevel().getTopY(),
		  boty = game.getLevel().getBottomY();
	for(const auto &pair : game.getLevel().getPushedTiles()) {
		const PushedTile &pushedTile = pair.second;
		glm::vec2 offset(pushedTile.translateX.value(), pushedTile.translateY.value());
		float z = getZFromY(pushedTile.translateY.value() - 0.5f, topy, boty);
		displayChunk(pushedTile.vao, tileShader, offset, z);
	}
	
	// Pushed tile shadows
	VAOS->bind("quad");
	setupShaderCam("tile_shadow_shader", w, h, DEFAULT_ZOOM, camMat);
	ShaderProgram &tileShadowShader = SHADERS->getShader("tile_shadow_shader");
	tileShadowShader.uniformFloat("shading", FLOOR_WALL_SHADING * FLOOR_SHADING * 0.5f);
	for(const auto &pair : game.getLevel().getPushedTiles()) {
		const PushedTile &pushedTile = pair.second;
		glm::mat4 transform = glm::mat4(1.0f);
		glm::vec3 pos(pushedTile.translateX.value(), pushedTile.translateY.value(), 1.0f);
		pos.y -= 1.0f;
		transform = glm::translate(transform, pos);
		tileShadowShader.uniformMat4x4("transform", transform);
		VAOS->draw();
	}

	// Display player	
	const Player &player = game.getPlayer();
	setupShaderCam("shadow_shader", w, h, DEFAULT_ZOOM, camMat);
	setupShaderCam("sprite_shader", w, h, DEFAULT_ZOOM, camMat);
	setupShaderCam("flat_sprite_shader", w, h, DEFAULT_ZOOM, camMat);
	if(!player.isDead()) {	
		glm::vec2 playerPos = player.getDisplayPos();
		displaySprite(player.sprite, playerPos, game.getLevel(), windowCamMat);
	}

	// Display enemies
	SHADERS->getShader("sprite_shader").use();
	SHADERS->getShader("sprite_shader").uniformVec4("multColor", colors::WHITE);
	SHADERS->getShader("sprite_shader").uniformVec4("color", colors::BLACK);
	unsigned int spriteCount = 0;
	for(const auto &enemy : game.getEnemies()) {
		if(enemy == nullptr)
			continue;
		glm::vec2 displayPos = enemy->getDisplayPos();
		if(displaySprite(enemy->sprite, displayPos, game.getLevel(), windowCamMat)) {
			spriteCount++;
			// Display health bar above the enemy
			if(enemy->health < enemy->maxHealth && enemy->health > 0) {
				for(int i = 0; i < enemy->maxHealth; i++) {
					const float HEART_SCALE = 0.3f;
					
					Sprite heart = Sprite("heart", glm::vec2(0.0f));
					if(i >= enemy->health)
						heart.spriteTexId = "heart_empty";
					
					// Set the position and scale of the heart icon
					float x = -HEART_SCALE * float(enemy->maxHealth) / 2.0f 
						+ HEART_SCALE * i + HEART_SCALE / 2.0f;
					heart.offset = glm::vec2(x, enemy->sprite.scale.y * 1.5f + 0.05f);
					heart.scale = glm::vec2(HEART_SCALE);
					
					glm::vec2 displayPos = enemy->getDisplayPos();
					displayPos.y -= enemy->sprite.scale.y / 2.0f;
					displayFlatSprite(heart, displayPos, game.getLevel(), windowCamMat);
				}
			}
		}
	}

	// Display dropped items
	for(const auto &item : game.getItems()) {
		if(item == nullptr)
			continue;
		glm::vec2 displayPos = item->getDisplayPos();
		if(displaySprite(item->sprite, displayPos, game.getLevel(), windowCamMat))
			spriteCount++;
	}

	// Display particles
	selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(1.0f));
	unsigned int particleCount = 0;
	for(const auto &particle : game.getParticles()) {
		if(particle == nullptr)
			continue;
		if(displayParticle(*particle, game.getLevel(), windowCamMat))
			particleCount++;
	}
}

EndScreenAction displayNkGui(Game &game, nk_context *ctx, int w, int h) {
	static float currentTime = 0.0f;
	static float playerDeathTime = 0.0f;
	const float GAME_OVER_DELAY = 1.0f;
	float dt = game.getTime() - currentTime;
	currentTime = game.getTime();

	if(!game.getPlayer().isDead()) {
		auto interactText = game.getInteractText();
		std::string text = interactText.first;
		Color color = interactText.second;
		gui::displayInteractText(ctx, w, h, text, color);
		if(!game.getLevel().lobby) {
			if(text.empty() && game.hud.showGooBarLabelTime > 0.0f)
				gui::displayGooBarLabel(ctx, w, h, game.getPlayer().getGooBarProgress());
			gui::displayControls(ctx, w, h);
			gui::displayTimer(ctx, w, h, game.getGameTime());
			gui::displayObjective(ctx, w, h, game.getObjective().getText());
		}
	}

	EndScreenAction endScreenAction = NONE;

	if(game.confirmMenu.visible)
		game.confirmMenu.display(ctx, w, h);
	else if(game.getPaused())
		gui::displayPauseMenu(ctx, w, h, game.hud.selectedItem);
	else if(playerDeathTime > GAME_OVER_DELAY) {
		if(game.getLevel().lobby) {
			playerDeathTime = 0.0f;
			return GO_TO_MAIN_MENU;
		}
		int selected = game.hud.selectedItem;
		float gameTime = game.getGameTime();
		int score = game.calculateScore();
		gui::displayGameOver(ctx, w, h, selected, gameTime, score);
		// Interact with the game over menu
		const gui::Menu gameOverMenu = gui::generateGameOverMenu();
		auto menuInteraction = gui::interactWithMenu(gameOverMenu, selected);
		int newSelected = menuInteraction.first;
		std::string action = menuInteraction.second;
		if(newSelected != selected) {
			SNDSRC->playidNoPause("click");
			game.hud.selectedItem = newSelected;
		}

		if(!action.empty()) {
			SNDSRC->playidNoPause("click");
			playerDeathTime = 0.0f;
		}

		if(action == "main_menu")
			endScreenAction = GO_TO_MAIN_MENU;
		else if(action == "quick_restart") {
			endScreenAction = QUICK_RESTART;
			if(game.getLevel().lobby)
				endScreenAction = LOBBY;
		}
		else if(action == "escape_pod")
			endScreenAction = LOBBY;
	}

	if(game.getPlayer().isDead()) {
		if(playerDeathTime + dt > GAME_OVER_DELAY && playerDeathTime <= GAME_OVER_DELAY) {
			glm::vec3 pos = glm::vec3(game.getPlayer().getDisplayPos(), 0.0f);
			if(!game.getLevel().lobby)
				SNDSRC->playid("splat", pos, 5.0f);
		}
		playerDeathTime += dt;
	}

	gui::displayTransition(ctx, w, h, game.hud.getTransition());

	return endScreenAction;
}

void initShaderUniforms() {
	ShaderProgram &flatSpriteShader = SHADERS->getShader("flat_sprite_shader");
	flatSpriteShader.use();
	flatSpriteShader.uniformInt("tex", 0);
	flatSpriteShader.uniformInt("colorTex", 1);
}

EndScreenAction runGame(GLFWwindow *window, Game &game, nk_context *ctx, nk_glfw *glfw) {
	game.hud.setTransition(0.7f);

	EndScreenAction endScreenAction = NONE;
	float dt = 0.0f;
	// Main loop
	while(!glfwWindowShouldClose(window) && endScreenAction == NONE) {
		float begin = glfwGetTime();

		if(game.hud.showSettings) {
			settingsScreen(window, game, ctx, glfw);
			begin = glfwGetTime();
		}
		else if(getKeyInputState(GLFW_KEY_M) == JUST_PRESSED
			&& !game.getLevel().lobby && !game.getPaused() && !game.getPlayer().isDead()) {
			// Open up the map
			SNDSRC->pauseAll();
			mapScreen(window, game, ctx, glfw);
			begin = glfwGetTime();
			SNDSRC->unpauseAll();
		}

		game.update(dt);
		game.updateHud(dt);

		game.updateChunkVaos();
		int w, h;
		glfwGetWindowSize(window, &w, &h);
		nk_glfw3_new_frame(glfw);
		display(game, w, h);
		if(!game.getLevel().lobby)
			hud(game, w, h);
		endScreenAction = displayNkGui(game, ctx, w, h);
		nk_glfw3_render(glfw, NK_ANTI_ALIASING_ON, MAX_ELEMENT_BUFFER, MAX_VERTEX_BUFFER);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_BLEND);	

		SNDSRC->cleanupSources();

		updateInputStates();
		glfwSwapBuffers(window);
		glfwPollEvents();

		gfx::outputErrors();

		dt = glfwGetTime() - begin;
	}

	game.clearVaos();
	return endScreenAction;
}

int main(int argc, char *argv[]) {
	srand(time(NULL));
	// Initialize audio device
	audio::SoundDevice* device = audio::SoundDevice::get();
	alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);

	bool useTestLevel = false;
#ifdef DEBUG
	for(int i = 1; i < argc; i++) {
		if(strcmp(argv[i], "--test") == 0)
			useTestLevel = true;
	}
#endif

	// Initialize the window
	GLFWwindow *window = initWindow();
	storeWindowInfo(window);
	// Load settings
	SETTINGS->loadFromFile(SETTINGS_PATH);
	alListenerf(AL_GAIN, SETTINGS->getVolume());
	if(SETTINGS->getFullscreen())
		glfwSetWindowMonitor(window, glfwGetPrimaryMonitor(), 0, 0, 1920, 1080, GLFW_DONT_CARE);

	Tile::initTiles("assets/tiles.impfile");
	VAOS->genSimple();
	// Setup shaders
	SHADERS->importFromFile("assets/shaders.impfile");
	initShaderUniforms();
	// Setup textures
	TEXTURES->importFromFile("assets/textures.impfile");
	SFX->importFromFile("assets/sfx.impfile");
	// Initialize Nuklear
	nk_glfw glfw = { 0 };
	nk_context *ctx;
	ctx = nk_glfw3_init(&glfw, window, NK_GLFW3_INSTALL_CALLBACKS);
	FONTS->importFromFile(&glfw, "assets/fonts.impfile");
	// TODO: add the ability to change the current language of the game
	// rather than hardcoding the language file path
	if(!gui::loadTranslation("assets/translations/en.impfile"))
		fprintf(stderr, "ERROR: Failed to load translation file.\n");	

	Game game = Game();
	game.restart();
	if(useTestLevel) {
		game.initLevel("test");
		game.getPlayer().setGooBarValue(1.0f);
	}

	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	// Run an intro cutscene before running the main loop
	if(!useTestLevel)
		cutscene(window, ctx, &glfw);
	GameScreen currentScreen = MAIN_MENU;
	if(useTestLevel)
		currentScreen = GAME;
	while(!glfwWindowShouldClose(window)) {
		std::string action = "";
		EndScreenAction endScreenAction;
		switch(currentScreen) {
		case GAME:
			endScreenAction = runGame(window, game, ctx, &glfw);
			SNDSRC->stopPausable();
			switch(endScreenAction) {
			case GO_TO_MAIN_MENU:
				currentScreen = MAIN_MENU;
				break;
			case LOBBY:
				game.restart();
				game.initLevel("lobby");
				break;
			case QUICK_RESTART: // Fall through
			default:
				game.restart();
				game.initLevel("cave");
				game.setCurrentLevel(1);
				break;
			}
			break;
		case MAIN_MENU:
			action = mainMenu(window, game, ctx, &glfw);
			if(action == "play") {
				currentScreen = GAME;
				game.restart();
				game.initLevel("lobby");
			}
			else if(action == "settings")
				currentScreen = SETTINGS_SCREEN;
			else if(action == "credits")
				currentScreen = CREDITS;
			else if(action == "quit")
				glfwSetWindowShouldClose(window, true);
			break;
		case CREDITS:
			creditsScreen(window, game, ctx, &glfw);
			currentScreen = MAIN_MENU;
			break;
		case SETTINGS_SCREEN:
			settingsScreen(window, game, ctx, &glfw);
			currentScreen = MAIN_MENU;
			break;
		}
	}

	// Clean up
	glfwTerminate();
	SNDSRC->stopAll();
	SNDSRC->cleanupSources();
	audio::SfxManager::get()->cleanup();
	audio::SoundDevice::get()->cleanup();
	SETTINGS->saveToFile(SETTINGS_PATH);
}
