#include "app.hpp"
#include "audio.hpp"
#include "assets.hpp"
#include "game.hpp"
#include "display.hpp"
#include "gui.hpp"
#include <glad/glad.h>
#include <nuklear/nuklear_glfw_gl3.h>

struct MenuElement {
	std::string text, action;
};

typedef std::vector<MenuElement> Menu;

const glm::vec2 TITLE_SCALE = glm::vec2(224.0f, 116.0f) * 2.0f;
const glm::vec2 TITLE_OFFSET = glm::vec2(TITLE_SCALE.x / 2.0f, -TITLE_SCALE.y / 2.0f + 28.0f);

static void displayMenu(
	const Menu &menu,
	Game &game,
	nk_context *ctx,
	nk_glfw *glfw,
	int w,
	int h
) {
	nk_style* s = &ctx->style;
	gui::UiZoom zoom = gui::getUiZoom(w, h);
	float zoomValue = gui::getUiZoomValue(w, h);

	// Display the main menu
	nk_style_push_style_item(ctx, &s->window.fixed_background, gui::TRANSPARENT);
	const float PADDING = 16.0f * zoomValue;
	const float ICON_SZ = 48.0f * zoomValue;
	float x = ICON_SZ + PADDING;
	float y = (TITLE_SCALE.y - (TITLE_OFFSET.y + TITLE_SCALE.y / 2.0f)) * zoomValue;
	if(nk_begin(ctx, "menu", nk_rect(x, y, w, h), NK_WINDOW_NO_SCROLLBAR)) {
		gui::setLargeFont(ctx, zoom);
		nk_layout_row_static(ctx, 32.0f * zoomValue, float(w), 1);
		int index = 0;
		for(const auto &element : menu) {
			std::string text = element.text;
			if(index == game.hud.selectedItem) {
				ctx->style.text.color = nk_rgb(255, 255, 0);
				text = "> " + text;
			}
			else
				ctx->style.text.color = nk_rgb(255, 255, 255);
			nk_label(ctx, text.c_str(), NK_TEXT_ALIGN_LEFT | NK_TEXT_ALIGN_TOP);
			index++;
		}
		FONTS->popFont(ctx);
	}
	nk_end(ctx);
	nk_style_pop_style_item(ctx);

	// Info text
	nk_style_push_style_item(ctx, &s->window.fixed_background, gui::TRANSPARENT);
	float width = w - 2.0f * PADDING, height = h - 2.0f * PADDING;
	if(nk_begin(ctx, "info", nk_rect(PADDING, PADDING, width, height), NK_WINDOW_NO_SCROLLBAR)) {
		ctx->style.text.color = nk_rgb(255, 255, 255);
		gui::setSmallFont(ctx, zoom);
		float rowHeight = 16.0f * zoomValue;
		nk_layout_row_static(ctx, height - 3.5f * rowHeight, width - PADDING, 1);
		nk_label(ctx, "", NK_TEXT_ALIGN_RIGHT | NK_TEXT_ALIGN_BOTTOM);
		nk_layout_row_static(ctx, rowHeight, width - PADDING, 1);
		nk_label(ctx, gui::getText("menu_instructions").c_str(), NK_TEXT_ALIGN_RIGHT | NK_TEXT_ALIGN_BOTTOM);
		nk_label(ctx, gui::getText("copyright").c_str(), NK_TEXT_ALIGN_RIGHT | NK_TEXT_ALIGN_BOTTOM);
		FONTS->popFont(ctx);
	}
	nk_end(ctx);
	nk_style_pop_style_item(ctx);

	// Transition rectangle
	gui::displayTransition(ctx, w, h, game.hud.getTransition());
}

static Menu createMenu() {
	return {
		{ .text = gui::getText("menu_play"), .action = "play" },
		{ .text = gui::getText("menu_settings"), .action = "" },
		{ .text = gui::getText("menu_credits"), .action = "" },
		{ .text = gui::getText("menu_quit"), .action = "quit" }
	};
}

std::string mainMenu(GLFWwindow *window, Game &game, nk_context *ctx, nk_glfw *glfw) {
	std::string action = "";

	audio::updateListener(glm::vec3(0.0f), glm::vec3(0.0f));
	// Generate a random cave level as the background
	game.initCaveLevel();
	Camera2D camera;
	game.hud.setTransition(1.0f);
	game.hud.selectedItem = 0;

	Menu menu = createMenu();

	struct {
		float scale = 64.0f;
		float scaleSpeed = 160.0f;
		float rotation = 0.0f;
		float rotationSpeed = 4.0f;
		glm::vec2 squishyScale = glm::vec2(1.0f);
		glm::vec2 squishyDelta = glm::vec2(0.05f, -0.05f);
	} titleAnimation;
	constexpr float ROTATION_LIMIT = 5.0f;
	constexpr float SQUISHY_LIMIT = 1.07f;

	if(rand() % 2 == 0)
		titleAnimation.rotationSpeed *= -1.0f;
	if(rand() % 2 == 0)
		titleAnimation.squishyDelta *= -1.0f;
	
	float dt = 0.0f;
	while(!glfwWindowShouldClose(window) && action.empty()) {	
		float begin = glfwGetTime();

		game.updateHud(dt);

		// Change the selected item
		if(getKeyInputState(GLFW_KEY_UP) == JUST_PRESSED) {
			game.hud.selectedItem--;
			SNDSRC->playid("click");
		}
		if(getKeyInputState(GLFW_KEY_DOWN) == JUST_PRESSED) {
			game.hud.selectedItem++;
			SNDSRC->playid("click");
		}
		if(game.hud.selectedItem < 0)
			game.hud.selectedItem = menu.size() - 1;
		else if(game.hud.selectedItem >= menu.size())
			game.hud.selectedItem = 0;

		if((getKeyInputState(GLFW_KEY_Z) == JUST_PRESSED ||
			getKeyInputState(GLFW_KEY_ENTER) == JUST_PRESSED)
			&& game.hud.getTransition() >= 0.99f) {
			action = menu.at(game.hud.selectedItem).action;
			SNDSRC->playid("splat");
		}

		if(game.hud.getTransition() >= 0.99f && titleAnimation.scale > 1.0f) {
			titleAnimation.scaleSpeed -= titleAnimation.scaleSpeed * dt;
			titleAnimation.scaleSpeed = std::max(titleAnimation.scaleSpeed, 32.0f);
			titleAnimation.scale = std::max(1.0f, titleAnimation.scale - dt * titleAnimation.scaleSpeed);
			if(titleAnimation.scale <= 1.0f)
				SNDSRC->playid("splat");
		}
		else {
			titleAnimation.rotation += titleAnimation.rotationSpeed * dt;
			if(titleAnimation.rotation > ROTATION_LIMIT && titleAnimation.rotationSpeed > 0.0f)
				titleAnimation.rotationSpeed *= -1.0f;
			else if(titleAnimation.rotation < -ROTATION_LIMIT && titleAnimation.rotationSpeed < 0.0f)
				titleAnimation.rotationSpeed *= -1.0f;

			titleAnimation.squishyScale += titleAnimation.squishyDelta * dt;
			if(titleAnimation.squishyScale.x > SQUISHY_LIMIT && titleAnimation.squishyDelta.x > 0.0f)
				titleAnimation.squishyDelta *= -1.0f;
			else if(titleAnimation.squishyScale.y > SQUISHY_LIMIT && titleAnimation.squishyDelta.y > 0.0f)
				titleAnimation.squishyDelta *= -1.0f;
		}

		int w, h;
		glfwGetWindowSize(window, &w, &h);
		
		glm::mat4 camMat = camera.getMat();
		glm::mat4 windowMat = calculateWindowMat(w, h, DEFAULT_ZOOM);
		glm::mat4 windowCamMat = windowMat * camMat;
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);	
		float zoom = gui::getUiZoomValue(w, h);
		setupShaderCam("tile_shader", w, h, DEFAULT_ZOOM, camMat);
		displayLevel(game.getTileVaos(), windowCamMat);
		
		Transform titleTransform = Transform(
			gui::getTopLeft(w, h) + TITLE_OFFSET * titleAnimation.scale,
			TITLE_SCALE * titleAnimation.scale * titleAnimation.squishyScale,
			titleAnimation.rotation
		);	
		setupShaderForUi("flat_sprite_shader", w, h, zoom);
		selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(1.0f));
		displayIcon("title", titleTransform);

		nk_glfw3_new_frame(glfw);
		displayMenu(menu, game, ctx, glfw, w, h);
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

	return action;
}
