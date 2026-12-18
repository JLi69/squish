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

#define MAX_VERTEX_BUFFER 512 * 1024
#define MAX_ELEMENT_BUFFER 128 * 1024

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

	selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(1.0f));
	unsigned int particleCount = 0;
	for(const auto &particle : game.getParticles()) {
		if(particle == nullptr)
			continue;
		if(displayParticle(*particle, game.getLevel(), windowCamMat))
			particleCount++;
	}

	// Display HUD
	float zoom = gui::getUiZoomValue(w, h);
	glm::vec4 topLeft = glm::vec4(
		-float(w) / 2.0f * 1.0f / zoom + 32.0f,
		float(h) / 2.0f * 1.0f / zoom - 32.0f,
		0.0f,
		1.0f
	);
	setupShaderForUi("flat_sprite_shader", w, h, zoom);
	if(!player.isDead()) {
		for(int i = player.getMaxHealth() - 1; i >= 0; i--) {
			glm::vec4 pos = topLeft + glm::vec4(48.0f, 0.0f, 0.0f, 0.0f) * float(i);
			float scale = 1.0f;
			if(i == player.getHealth() - 1 && player.getHealth() > 1)
				scale = sin(game.getTime() * M_PI * 0.75f) * 0.1f + 1.1f;
			else if(i == player.getHealth() - 1 && player.getHealth() == 1)
				scale = sin(game.getTime() * M_PI) * 0.2f + 1.1f;
			scale *= 48.0f;
			selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(0.0f));
			if(i < player.getHealth())
				displayIcon("heart", Transform(pos, glm::vec2(scale)));
			else
				displayIcon("heart_empty", Transform(pos, glm::vec2(scale)));
		}
	}

	setupShaderForUi("flat_color_shader", w, h, zoom);

	glm::vec4 bottom = glm::vec4(
		0.0f,
		-float(h) / 2.0f * 1.0f / zoom,
		0.0f,
		1.0f
	);

	if(!player.isDead()) {
		// Display 'goo bar'
		Transform transform;
		float gooBarWidth = float(w) * 0.6f;
		float gooBarHeight = gooBarWidth * 0.03f;
		glm::vec2 size = glm::vec2(gooBarWidth, gooBarHeight) / zoom;
		glm::vec4 offset = glm::vec4(
			0.0f, 
			gooBarHeight / 2.0f, 
			0.0f, 
			0.0f
		) / zoom + glm::vec4(0.0f, 20.0f, 0.0f, 0.0f) * zoom;

		// Outline
		transform = Transform(bottom + offset, size + glm::vec2(5.0f));
		displayColorRect(transform, Color(0.0f, 0.75f, 0.0f, 0.5f));
		// Display background
		transform = Transform(bottom + offset, size);
		displayColorRect(transform, Color(0.0f, 0.25f, 0.0f, 0.5f));
		// Progress bar	
		glm::vec2 progress = glm::vec2(size.x * game.hud.displayGooBarProgress, size.y);
		glm::vec4 progressOffset = glm::vec4(-size.x / 2.0f + progress.x / 2.0f, 0.0f, 0.0f, 0.0f);
		transform = Transform(bottom + offset + progressOffset, progress);
		displayColorRect(transform, Color(0.2f, 1.0f, 0.2f, 0.3f));
		// Goo bomb icon
		float scale = 1.0f;
		if(player.getGooBarProgress() >= 1.0f)
			scale = sin(game.getTime() * M_PI * 1.5f) * 0.1f + 1.1f;
		scale *= 56.0f;
		setupShaderForUi("flat_sprite_shader", w, h, zoom);
		glm::vec4 iconPos = bottom + offset + glm::vec4(size.x / 2.0f, 6.0f, 0.0f, 0.0f);
		Transform gooBombTransform = Transform(iconPos, glm::vec2(scale), -20.0f);
		selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(0.0f));
		displayIcon("goo_bomb_icon", gooBombTransform);

		// Display goo bomb counter
		iconPos = topLeft + glm::vec4(4.0f, -50.0f, 0.0f, 0.0f);
		gooBombTransform = Transform(iconPos, glm::vec2(56.0f), -20.0f);
		gooBombTransform.scale *= game.hud.gooBombScale;
		selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(0.0f));
		displayIcon("goo_bomb_icon", gooBombTransform);

		glm::vec2 digitScale = glm::vec2(9.0f, 16.0f) * 2.0f;
		Transform digitTransform = Transform(
			iconPos + glm::vec4(35.0f, -4.0f, 0.0f, 0.0f),
			digitScale
		);
		displayUint(digitTransform, colors::WHITE, player.gooBombCount);

		// Display goo coin counter
		iconPos = topLeft + glm::vec4(2.0f, -110.0f, 0.0f, 0.0f);
		Transform gooCoinTransform = Transform(iconPos, glm::vec2(40.0f));
		gooCoinTransform.scale *= game.hud.gooCoinScale;
		selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(0.0f));
		displayIcon("goo_coin", gooCoinTransform);

		digitTransform = Transform(
			iconPos + glm::vec4(38.0f, 0.0f, 0.0f, 0.0f),
			digitScale
		);
		displayUint(digitTransform, colors::WHITE, int(game.hud.gooCoinDisplayNum));
	}

	// Display pause screen	
	if(game.getPaused()) {
		setupShaderForUi("flat_color_shader", w, h, 1.0f);
		Transform transform = Transform(glm::vec2(0.0f), glm::vec2(w, h));
		displayColorRect(transform, Color(0.2f, 0.2f, 0.2f, 0.7f));
	}
}

void displayGui(Game &game, nk_context *ctx, int w, int h, float dt) {
	static float playerDeathTime = 0.0f;
	const float GAME_OVER_DELAY = 1.0f;

	if(game.getPaused())
		gui::displayPauseMenu(ctx, w, h);
	else if(playerDeathTime > GAME_OVER_DELAY)
		gui::displayGameOver(ctx, w, h);

	if(game.getPlayer().isDead()) {
		if(playerDeathTime + dt > GAME_OVER_DELAY && playerDeathTime <= GAME_OVER_DELAY) {
			glm::vec3 pos = glm::vec3(game.getPlayer().getDisplayPos(), 0.0f);
			SNDSRC->playid("splat", pos, 5.0f);
		}
		playerDeathTime += dt;
	}
}

void initShaderUniforms() {
	ShaderProgram &flatSpriteShader = SHADERS->getShader("flat_sprite_shader");
	flatSpriteShader.use();
	flatSpriteShader.uniformInt("tex", 0);
	flatSpriteShader.uniformInt("colorTex", 1);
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
	if(useTestLevel) {
		game.initTestLevel();
		game.getPlayer().setGooBarValue(1.0f);
	}
	else {
		game.initCaveLevel();
	}

	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LEQUAL);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	float dt = 0.0f;
	// Main loop
	while(!glfwWindowShouldClose(window)) {
		float begin = glfwGetTime();

		game.update(dt);
		game.updateHud(dt);

		game.updateChunkVaos();
		int w, h;
		glfwGetWindowSize(window, &w, &h);
		nk_glfw3_new_frame(&glfw);
		display(game, w, h);
		displayGui(game, ctx, w, h, dt);
		nk_glfw3_render(&glfw, NK_ANTI_ALIASING_ON, MAX_ELEMENT_BUFFER, MAX_VERTEX_BUFFER);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_BLEND);

		SNDSRC->cleanupSources();

		updateInputStates();
		glfwSwapBuffers(window);
		glfwPollEvents();

		gfx::outputErrors();

		dt = glfwGetTime() - begin;
	}

	// Clean up
	glfwTerminate();
	SNDSRC->stopAll();
}
