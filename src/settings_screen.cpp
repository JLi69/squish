#include "game_screens.hpp"
#include "settings.hpp"
#include "audio.hpp"
#include "app.hpp"
#include "gui.hpp"
#include "assets.hpp"
#include "generate_level.hpp"
#include "tilemap_gfx.hpp"

static struct {
	int x = 0, y = 0;
	int w = DEFAULT_WIDTH, h = DEFAULT_HEIGHT;
} wininfo;

void storeWindowInfo(GLFWwindow *window) {
	glfwGetWindowSize(window, &wininfo.w, &wininfo.h);
	glfwGetWindowPos(window, &wininfo.x, &wininfo.y);
}

static std::string boolToStr(bool flag) {
	return flag ? "ON" : "OFF";
}

static gui::Menu generateSettingsMenu() {
	char str[256];
	snprintf(
		str, 255, 
		gui::getText("fullscreen_option").c_str(), 
		boolToStr(SETTINGS->getFullscreen()).c_str()
	);
	std::string fullscreenText(str);
	int volumePerc = int(SETTINGS->getVolume() * 100.0f);
	snprintf(
		str, 255, 
		gui::getText("volume_option").c_str(), 
		volumePerc
	);
	std::string volumeText(str);
	return {
		{ .text = fullscreenText, .action = "fullscreen" },
		{ .text = volumeText, .action = "volume" },
		{ .text = gui::getText("reset_option"), .action = "reset" },
		{ .text = gui::getText("exit_settings"), .action = "exit" },
	};
}

static std::vector<std::string> generateInstructions() {
	return {
		gui::getText("fullscreen_instructions"),
		gui::getText("volume_instructions"),
	};
}

static void displaySettingsGui(nk_context *ctx, int w, int h, int selected) {
	nk_style* s = &ctx->style;
	gui::UiZoom zoom = gui::getUiZoom(w, h);
	float zoomVal = gui::getUiZoomValue(w, h);

	auto instructions = generateInstructions();
	
	nk_style_push_style_item(ctx, &s->window.fixed_background, gui::TRANSPARENT);
	const float PADDING = 16.0f * zoomVal;
	if(nk_begin(ctx, "game_over", nk_rect(PADDING, PADDING, w - 2.0f * PADDING, h - 2.0f * PADDING), 
		NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BACKGROUND)) {		
		ctx->style.text.color = nk_rgb(255, 255, 255);
		gui::setLargeFont(ctx, zoom);
		nk_layout_row_static(ctx, 48.0f * zoomVal, float(w), 1);
		nk_label(ctx, gui::getText("settings_title").c_str(), NK_TEXT_ALIGN_LEFT);
		FONTS->popFont(ctx);
		if(selected < instructions.size() && !instructions.at(selected).empty()) {
			gui::setRegularFont(ctx, zoom);
			nk_label(ctx, instructions.at(selected).c_str(), NK_TEXT_ALIGN_LEFT);
			FONTS->popFont(ctx);
		}
	}
	nk_end(ctx);
	nk_style_pop_style_item(ctx);

	gui::Menu menu = generateSettingsMenu();
	struct nk_rect settingsRect = nk_rect(PADDING, 96.0f * zoomVal, w - 2.0f * PADDING, h);
	gui::displayMenu(ctx, menu, selected, settingsRect, NK_TEXT_ALIGN_LEFT, 
		NK_WINDOW_BACKGROUND, zoom, "> %s");
}

static void toggleFullscreen(GLFWwindow *window) {
	if(!SETTINGS->getFullscreen())
		storeWindowInfo(window);

	SETTINGS->setFullscreen(!SETTINGS->getFullscreen());
	if(SETTINGS->getFullscreen())
		// Go to fullscreen mode
		glfwSetWindowMonitor(window, glfwGetPrimaryMonitor(), 0, 0, 1920, 1080, GLFW_DONT_CARE);
	else {	
		// Return back to not-fullscreen mode
		glfwSetWindowMonitor(window, NULL, wininfo.x, wininfo.y, wininfo.w, wininfo.h, GLFW_DONT_CARE);
	}
}

static void adjustVolume(float dt) {	
	constexpr int VOLUME_STEP = 5;
	const int currentVol = int(SETTINGS->getVolume() * 100.0f);
	int newVol = currentVol;

	// Have to hold down the left or right arrow by this amount of time
	// (in seconds) before the volume changes
	constexpr float ADJUST_DELAY = 0.1f;
	static float adjustTimer = 0.0f;

	int change = 0;
	bool updateTimer = false;
	if(isPressed(getKeyInputState(GLFW_KEY_LEFT))) {
		change += -VOLUME_STEP;
		updateTimer = true;
	}
	if(isPressed(getKeyInputState(GLFW_KEY_RIGHT))) {
		change += VOLUME_STEP;
		updateTimer = true;
	}

	if(getKeyInputState(GLFW_KEY_LEFT) == JUST_PRESSED
		|| getKeyInputState(GLFW_KEY_RIGHT) == JUST_PRESSED)
		adjustTimer = ADJUST_DELAY;

	// Mute volume
	if(isPressed(getKeyInputState(GLFW_KEY_M))) {
		newVol = 0;
		SETTINGS->setVolume(0.0f);
		alListenerf(AL_GAIN, SETTINGS->getVolume());
		return;
	}

	adjustTimer = updateTimer ? (adjustTimer + dt) : 0.0f;
	if(adjustTimer >= ADJUST_DELAY) {
		newVol += change;
		if(newVol < 0 || newVol > 100)
			return;
		adjustTimer = 0.0f;
		SNDSRC->playid("click");
		SETTINGS->setVolume(float(newVol) / 100.0f);
		if(change != 0)
			alListenerf(AL_GAIN, SETTINGS->getVolume());
	}
}

void settingsScreen(GLFWwindow *window, Game &game, nk_context *ctx, nk_glfw *glfw) {
	game.hud.selectedItem = 0;
	game.hud.setTransition(1.0f);

	std::mt19937 rng;
	std::random_device rd;
	rng.seed(rd());
	GeneratedLevel level = genCaveLevel(rng);
	TileVaos vaos = getTileMapVaos(level.level);
	Camera2D camera;
	float dt = 0.0f;
	gui::Menu menu = generateSettingsMenu();
	while(!glfwWindowShouldClose(window)) {	
		float begin = glfwGetTime();

		// Leave settings screen
		if(getKeyInputState(GLFW_KEY_ESCAPE) == JUST_PRESSED)
			break;

		game.updateHud(dt);
		auto menuInteraction = gui::interactWithMenu(menu, game.hud.selectedItem);
		int newSelected = menuInteraction.first;
		std::string action = menuInteraction.second;
		if(newSelected != game.hud.selectedItem) {
			game.hud.selectedItem = newSelected;
			SNDSRC->playid("click");
		}

		if(!action.empty())
			SNDSRC->playid("click");

		if(action == "fullscreen")
			toggleFullscreen(window);
		else if(menu.at(game.hud.selectedItem).action == "volume")
			adjustVolume(dt);
		else if(action == "reset") {
			// Return back to not-fullscreen mode
			SETTINGS->restoreDefaults();
			glfwSetWindowMonitor(window, NULL, wininfo.x, wininfo.y, wininfo.w, wininfo.h, GLFW_DONT_CARE);
			alListenerf(AL_GAIN, SETTINGS->getVolume());
		}
		else if(action == "exit")
			break;

		int w, h;
		glfwGetWindowSize(window, &w, &h);

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glm::mat4 camMat = camera.getMat();
		glm::mat4 windowMat = calculateWindowMat(w, h, DEFAULT_ZOOM);
		glm::mat4 windowCamMat = windowMat * camMat;
		setupShaderCam("tile_shader", w, h, DEFAULT_ZOOM, camMat);
		displayLevel(vaos, windowCamMat);

		nk_glfw3_new_frame(glfw);
		displaySettingsGui(ctx, w, h, game.hud.selectedItem);
		gui::displayTransition(ctx, w, h, game.hud.getTransition());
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

	game.hud.selectedItem = 0;

	for(auto &pair : vaos) {
		gfx::Vao &vao = pair.second;
		gfx::destroyVao(vao);
	}

	SETTINGS->saveToFile(SETTINGS_PATH);
}
