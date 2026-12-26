#include "app.hpp"
#include "audio.hpp"
#include "assets.hpp"
#include "display.hpp"
#include "gui.hpp"
#include "game_screens.hpp"

const glm::vec2 TITLE_SCALE = glm::vec2(224.0f, 116.0f) * 2.0f;
const glm::vec2 TITLE_OFFSET = glm::vec2(TITLE_SCALE.x / 2.0f, -TITLE_SCALE.y / 2.0f + 28.0f);

static void displayMainMenu(
	const gui::Menu &menu,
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
	const float PADDING = 16.0f * zoomValue;
	const float ICON_SZ = 48.0f * zoomValue;
	float x = ICON_SZ + PADDING;
	float y = (TITLE_SCALE.y - (TITLE_OFFSET.y + TITLE_SCALE.y / 2.0f)) * zoomValue;
	struct nk_rect rect = nk_rect(x, y, w, h);
	gui::displayMenu(ctx, menu, game.hud.selectedItem, rect, 
		NK_TEXT_ALIGN_LEFT, NK_WINDOW_BACKGROUND, zoom, "> %s");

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

static gui::Menu createMenu() {
	return {
		{ .text = gui::getText("menu_play"), .action = "play" },
		{ .text = gui::getText("menu_settings"), .action = "settings" },
		{ .text = gui::getText("menu_credits"), .action = "credits" },
		{ .text = gui::getText("menu_quit"), .action = "quit" }
	};
}

std::string mainMenu(GLFWwindow *window, Game &game, nk_context *ctx, nk_glfw *glfw) {
	std::string action = "";

	audio::updateListener(glm::vec3(0.0f), glm::vec3(0.0f));
	// Generate a random cave level as the background	
	game.restart();
	game.initLevel("cave");
	Camera2D camera;
	game.hud.setTransition(1.0f);
	game.hud.selectedItem = 0;

	gui::Menu menu = createMenu();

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
		auto menuInteraction = gui::interactWithMenu(menu, game.hud.selectedItem);
		int newSelected = menuInteraction.first;
		if(game.hud.getTransition() >= 0.99f)
			action = menuInteraction.second;
		if(newSelected != game.hud.selectedItem) {
			SNDSRC->playidNoPause("click");
			game.hud.selectedItem = newSelected;
		}

		if(!action.empty())
			SNDSRC->playidNoPause("splat");

		if(game.hud.getTransition() >= 0.25f && titleAnimation.scale > 1.0f) {
			titleAnimation.scaleSpeed -= titleAnimation.scaleSpeed * dt;
			titleAnimation.scaleSpeed = std::max(titleAnimation.scaleSpeed, 32.0f);
			titleAnimation.scale = std::max(1.0f, titleAnimation.scale - dt * titleAnimation.scaleSpeed);
			if(titleAnimation.scale <= 1.0f)
				SNDSRC->playidNoPause("splat");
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
		displayMainMenu(menu, game, ctx, glfw, w, h);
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
