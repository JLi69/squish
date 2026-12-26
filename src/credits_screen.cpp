#include "game_screens.hpp"
#include "app.hpp"
#include "display.hpp"
#include "assets.hpp"
#include "gui.hpp"
#include <fstream>

constexpr int MAX_LINES_VISIBLE = 24;
constexpr float SCROLL_SPEED = 15.0f; // Lines per second

struct Credits {
	std::vector<std::string> lines;
	// For scrolling
	float upTime = 0.0f, downTime = 0.0f;
	int startLine = 0;
};

static void displayCredits(nk_context *ctx, int w, int h, const Credits &credits) {
	gui::UiZoom zoom = gui::getUiZoom(w, h);
	float zoomValue = gui::getUiZoomValue(w, h);

	const float PADDING = 16.0f * zoomValue;
	nk_style* s = &ctx->style;
	nk_style_push_style_item(ctx, &s->window.fixed_background, gui::TRANSPARENT);
	float width = w - 2.0f * PADDING;
	float height = h - 2.0f * PADDING;
	if(nk_begin(ctx, "credits", nk_rect(PADDING, PADDING, width, height), 
		NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BACKGROUND)) {
		ctx->style.text.color = nk_rgb(255, 255, 255);
		
		nk_layout_row_static(ctx, 48.0f * zoomValue, width - PADDING * 2.0f, 1);	
		gui::setLargeFont(ctx, zoom);
		nk_label(ctx, gui::getText("credits_title").c_str(), NK_TEXT_ALIGN_LEFT);
		FONTS->popFont(ctx);

		nk_layout_row_static(ctx, 24.0f * zoomValue, width - PADDING * 2.0f, 1);	
		gui::setRegularFont(ctx, zoom);
		nk_label(ctx, gui::getText("exit_credits").c_str(), NK_TEXT_ALIGN_LEFT);
		nk_label(ctx, gui::getText("scroll_credits").c_str(), NK_TEXT_ALIGN_LEFT);
		nk_label(ctx, "", NK_TEXT_ALIGN_LEFT);

		nk_layout_row_dynamic(ctx, 24.0f * zoomValue, 1);
		for(int i = credits.startLine; i < credits.startLine + MAX_LINES_VISIBLE; i++) {
			if(i >= credits.lines.size())
				break;
			std::string line = credits.lines.at(i);
			nk_label(ctx, line.c_str(), NK_TEXT_ALIGN_LEFT);
		}
		nk_label(ctx, "", NK_TEXT_ALIGN_LEFT | NK_TEXT_ALIGN_TOP);

		FONTS->popFont(ctx);
	}
	nk_end(ctx);
	nk_style_pop_style_item(ctx);
}

static std::vector<std::string> loadCredits(const char *path) {
	std::vector<std::string> credits;

	std::ifstream creditsFile(path);

	if(!creditsFile.is_open()) {
		fprintf(stderr, "Error: unable to load %s\n", path);
		return { "Error: unable to load " + std::string(path) };
	}

	std::string line;
	while(std::getline(creditsFile, line))
		credits.push_back(line);

	creditsFile.close();

	return credits;
}

void creditsScreen(GLFWwindow *window, Game &game, nk_context *ctx, nk_glfw *glfw) {
	// Generate a random cave level as the background	
	game.restart();
	game.initLevel("cave");
	
	Camera2D camera;
	game.hud.setTransition(1.0f);

	Credits credits;
	credits.lines = loadCredits("assets/credits.txt");

	float dt = 0.0f;
	while(!glfwWindowShouldClose(window)) {
		float begin = glfwGetTime();

		// Leave credits screen
		if(getKeyInputState(GLFW_KEY_ESCAPE) == JUST_PRESSED ||
			getKeyInputState(GLFW_KEY_ENTER) == JUST_PRESSED)
			break;
		game.updateHud(dt);

		// Scroll the credits
		if(isPressed(getKeyInputState(GLFW_KEY_DOWN)))
			credits.downTime += dt;
		if(isPressed(getKeyInputState(GLFW_KEY_UP)))
			credits.upTime += dt;
		if(credits.downTime > 1.0f / SCROLL_SPEED) {
			credits.downTime = 0.0f;
			credits.startLine++;
		}
		if(credits.upTime > 1.0f / SCROLL_SPEED) {
			credits.upTime = 0.0f;
			credits.startLine--;
		}
		credits.startLine = std::max(credits.startLine, 0);
		int maxLine = int(credits.lines.size()) - MAX_LINES_VISIBLE / 4;
		credits.startLine = std::min(credits.startLine, maxLine);

		int w, h;
		glfwGetWindowSize(window, &w, &h);

		glm::mat4 camMat = camera.getMat();
		glm::mat4 windowMat = calculateWindowMat(w, h, DEFAULT_ZOOM);
		glm::mat4 windowCamMat = windowMat * camMat;
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);	
		setupShaderCam("tile_shader", w, h, DEFAULT_ZOOM, camMat);
		displayLevel(game.getTileVaos(), windowCamMat);

		nk_glfw3_new_frame(glfw);
		displayCredits(ctx, w, h, credits);
		gui::displayTransition(ctx, w, h, game.hud.getTransition());
		nk_glfw3_render(glfw, NK_ANTI_ALIASING_ON, MAX_ELEMENT_BUFFER, MAX_VERTEX_BUFFER);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_BLEND);	

		updateInputStates();
		glfwSwapBuffers(window);
		glfwPollEvents();
		
		dt = glfwGetTime() - begin;
	}

	game.clearVaos();
}
