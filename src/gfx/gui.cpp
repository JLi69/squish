#define _USE_MATH_DEFINES
#include <cmath>
#include "gui.hpp"
#include "assets.hpp"
#include "app.hpp"
#include "string_utils.hpp"
#include <unordered_map>

static std::unordered_map<std::string, std::string> translations;
static std::string menuTitle = "menu";

namespace gui {
	void setTitleFont(nk_context *ctx, UiZoom zoom) {
		switch(zoom) {
		case VERY_SMALL:
			FONTS->pushFont(ctx, "title_font_48pt");
			break;
		case SMALL:
			FONTS->pushFont(ctx, "title_font_96pt");
			break;
		case NORMAL:
			FONTS->pushFont(ctx, "title_font_128pt");
			break;
		case LARGE:
			FONTS->pushFont(ctx, "title_font_180pt");
			break;
		}
	}

	void setLargeFont(nk_context *ctx, UiZoom zoom) {
		switch(zoom) {
		case VERY_SMALL:
			FONTS->pushFont(ctx, "regular_24pt");
			break;
		case SMALL:
			FONTS->pushFont(ctx, "regular_32pt");
			break;
		case NORMAL:
			FONTS->pushFont(ctx, "regular_48pt");
			break;
		case LARGE:
			FONTS->pushFont(ctx, "large_72pt");
			break;
		}
	}

	void setRegularFont(nk_context *ctx, UiZoom zoom) {
		switch(zoom) {
		case VERY_SMALL:
			FONTS->pushFont(ctx, "regular_14pt");
			break;
		case SMALL:
			FONTS->pushFont(ctx, "regular_24pt");
			break;
		case NORMAL:
			FONTS->pushFont(ctx, "regular_32pt");
			break;
		case LARGE:
			FONTS->pushFont(ctx, "regular_48pt");
			break;
		}
	}

	void setSmallFont(nk_context *ctx, UiZoom zoom) {
		switch(zoom) {
		case VERY_SMALL:
			FONTS->pushFont(ctx, "small_10pt");
			break;
		case SMALL:
			FONTS->pushFont(ctx, "small_15pt");
			break;
		case NORMAL:
			FONTS->pushFont(ctx, "small_20pt");
			break;
		case LARGE:
			FONTS->pushFont(ctx, "small_30pt");
			break;
		}
	}

	void displayPauseMenu(nk_context *ctx, int w, int h, int selected) {
		nk_style* s = &ctx->style;
		UiZoom zoom = getUiZoom(w, h);
		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);

		const nk_style_item background = nk_style_item_color(nk_rgba(50, 50, 50, 180));
		nk_style_push_style_item(ctx, &s->window.fixed_background, background);
		nk_begin(ctx, "pause_background", nk_rect(0, 0, w, h), 
			NK_WINDOW_NO_SCROLLBAR);
		nk_end(ctx);
		nk_style_pop_style_item(ctx);

		float offset = 6.0f * getUiZoomValue(w, h);
		if(nk_begin(ctx, "pause_shadow", nk_rect(offset, offset, w, h), NK_WINDOW_NO_SCROLLBAR)) {		
			ctx->style.text.color = nk_rgb(180, 180, 180);
			setTitleFont(ctx, zoom);
			nk_layout_row_static(ctx, float(h) * 0.4f, float(w), 1);
			nk_label(ctx, getText("pause_title").c_str(), NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);
		nk_style_pop_style_item(ctx);

		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);
		if(nk_begin(ctx, "pause", nk_rect(0, 0, w, h), NK_WINDOW_NO_SCROLLBAR)) {		
			ctx->style.text.color = nk_rgb(255, 255, 255);
			setTitleFont(ctx, zoom);
			nk_layout_row_static(ctx, float(h) * 0.4f, float(w), 1);
			nk_label(ctx, getText("pause_title").c_str(), NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);
		nk_style_pop_style_item(ctx);

		struct nk_rect menuRect = nk_rect(0, float(h) * 0.5f, w, float(h) * 0.5f);
		Menu pauseMenu = generatePauseMenu();
		setMenuTitle("pause_menu");
		displayMenu(ctx, pauseMenu, selected, menuRect,
			NK_TEXT_ALIGN_CENTERED, 0, zoom, "> %s <");
		resetMenuTitle();
	}

	void displayGameOver(nk_context *ctx, int w, int h, int selected, float time, int score, bool endOfDemo) {
		nk_style* s = &ctx->style;
		UiZoom zoom = getUiZoom(w, h);
		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);

		float offset = 6.0f * getUiZoomValue(w, h);
		if(nk_begin(ctx, "game_over_shadow", nk_rect(offset, offset, w, h), NK_WINDOW_NO_SCROLLBAR)) {		
			ctx->style.text.color = nk_rgb(96, 200, 12);
			setTitleFont(ctx, zoom);
			nk_layout_row_static(ctx, float(h) * 0.4f, float(w), 1);
			nk_label(ctx, getText("game_over").c_str(), NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);

		if(nk_begin(ctx, "game_over", nk_rect(0, 0, w, h), NK_WINDOW_NO_SCROLLBAR)) {		
			ctx->style.text.color = nk_rgb(128, 255, 16);
			setTitleFont(ctx, zoom);
			nk_layout_row_static(ctx, float(h) * 0.4f, float(w), 1);
			nk_label(ctx, getText("game_over").c_str(), NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);

			ctx->style.text.color = nk_rgb(255, 255, 255);
			nk_layout_row_static(ctx, 32.0f * getUiZoomValue(w, h), float(w), 1);
			setRegularFont(ctx, zoom);
			char statsStr[128];
			std::string formattedTime = str_utils::formatTime(time);
			snprintf(statsStr, 127, getText("game_over_stats").c_str(), formattedTime.c_str(), score);
			nk_label(ctx, statsStr, NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);

			if(endOfDemo) {
				setSmallFont(ctx, zoom);
				nk_label(ctx, getText("end_of_demo").c_str(), NK_TEXT_ALIGN_CENTERED);
				FONTS->popFont(ctx);
			}
		}	

		nk_end(ctx);
		nk_style_pop_style_item(ctx);

		struct nk_rect menuRect = nk_rect(0, float(h) * 0.5f, w, float(h) * 0.5f);
		if(endOfDemo) {
			menuRect.y += 24.0f * getUiZoomValue(w, h);
		}
		Menu gameOverMenu = generateGameOverMenu();
		displayMenu(ctx, gameOverMenu, selected, menuRect,
			NK_TEXT_ALIGN_CENTERED, 0, zoom, "> %s <");
	}

	void displayInteractText(nk_context *ctx, int w, int h, const std::string &text, Color color) {
		if(text.empty())
			return;

		nk_style* s = &ctx->style;
		UiZoom zoom = getUiZoom(w, h);
		// Position this above the goo bar, so calculate the goo bar's position
		const float PADDING = 4.0f;
		Transform gooBarTransform = getGooBarTransform(w, h);
		glm::vec2 offset = gooBarTransform.pos - gui::getBottom(w, h);
		float zoomVal = gui::getUiZoom(w, h);
		float gooBarHeight = gooBarTransform.scale.y;
		float height = h - offset.y - (gooBarHeight / 2.0f + PADDING) * zoomVal;
		
		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);
		if(nk_begin(ctx, "interact", nk_rect(0, 0, w, h),
			NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BACKGROUND)) {	
			ctx->style.text.color = 
				nk_rgb(int(255.0f * color.r), int(255.0f * color.g), int(255.0f * color.b));
			setRegularFont(ctx, zoom);
			nk_layout_row_static(ctx, height, float(w), 1);
			nk_label(ctx, text.c_str(), NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);
		nk_style_pop_style_item(ctx);
	}

	void displayControls(nk_context *ctx, int w, int h) {
		std::vector<std::string> text = {
			getText("map"),
			getText("bomb"),
		};

		nk_style* s = &ctx->style;
		UiZoom zoom = getUiZoom(w, h);
		float zoomValue = getUiZoomValue(w, h);
		float height = 24.0f * float(text.size()) * zoomValue;
		const float PADDING = 8.0f * zoomValue;
		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);
		if(nk_begin(ctx, "controls", nk_rect(PADDING, h - height - PADDING, w, height), NK_WINDOW_NO_SCROLLBAR)) {	
			ctx->style.text.color = nk_rgb(255, 255, 255);
			setSmallFont(ctx, zoom);
			nk_layout_row_static(ctx, 14.0f * zoomValue, float(w), 1);
			for(const std::string &s : text)
				nk_label(ctx, s.c_str(), NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_LEFT);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);
		nk_style_pop_style_item(ctx);
	}

	void displayObjective(nk_context *ctx, int w, int h, const std::string &text) {
		nk_style* s = &ctx->style;
		UiZoom zoom = getUiZoom(w, h);
		float zoomValue = getUiZoomValue(w, h);
		const float PADDING = 8.0f * zoomValue;
		float width = w - 2.0f * PADDING;
		float height = 24.0f * float(text.size()) * zoomValue;
		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);
		if(nk_begin(ctx, "objective", nk_rect(PADDING, PADDING, width, height), 
			NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BACKGROUND)) {	
			ctx->style.text.color = nk_rgb(255, 255, 255);
			setSmallFont(ctx, zoom);
			nk_layout_row_static(ctx, 14.0f * zoomValue, width - PADDING, 1);
			nk_label(ctx, text.c_str(), NK_TEXT_ALIGN_RIGHT);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);
		nk_style_pop_style_item(ctx);
	}

	void displayGooBarLabel(nk_context *ctx, int w, int h, float progress) {
		nk_style* s = &ctx->style;
		UiZoom zoom = getUiZoom(w, h);
		// Position this above the goo bar, so calculate the goo bar's position
		const float PADDING = 4.0f;
		Transform gooBarTransform = getGooBarTransform(w, h);
		glm::vec2 offset = gooBarTransform.pos - gui::getBottom(w, h);
		float zoomVal = gui::getUiZoom(w, h);
		float gooBarHeight = gooBarTransform.scale.y;
		float height = h - offset.y - (gooBarHeight / 2.0f + PADDING) * zoomVal - 2.0f;
		
		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);
		if(nk_begin(ctx, "goo_bar_label", nk_rect(0, 0, w, h),
			NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BACKGROUND)) {	
			ctx->style.text.color = nk_rgb(0, 255, 0);
			setSmallFont(ctx, zoom);
			nk_layout_row_static(ctx, height, float(w), 1);
			char text[512];
			int perc = int(progress * 100.0f);
			snprintf(text, 511, gui::getText("goo_bar_label").c_str(), perc);
			nk_label(ctx, text, NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);
		nk_style_pop_style_item(ctx);
	}

	void displayTransition(nk_context * ctx, int w, int h, float transition) {	
		nk_style* s = &ctx->style;
		int alpha = int((1.0f - transition) * 255.0f);
		nk_style_item background = nk_style_item_color(nk_rgba(0, 0, 0, alpha));
		nk_style_push_style_item(ctx, &s->window.fixed_background, background);
		nk_begin(ctx, "transition", nk_rect(0, 0, w, h), NK_WINDOW_NO_SCROLLBAR);
		nk_end(ctx);
		nk_style_pop_style_item(ctx);
	}

	void displayTimer(nk_context * ctx, int w, int h, float time) {
		nk_style* s = &ctx->style;
		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);
		UiZoom zoom = getUiZoom(w, h);
		float zoomValue = getUiZoomValue(w, h);
		float PADDING = 16.0f * zoomValue;
		if(nk_begin(ctx, "timer", nk_rect(0, 0, w, h), 
			NK_WINDOW_NO_SCROLLBAR|NK_WINDOW_BACKGROUND)) {
			ctx->style.text.color = nk_rgb(255, 255, 255);
			setRegularFont(ctx, zoom);
			nk_layout_row_static(ctx, float(h) - PADDING, float(w) - PADDING, 1);
			std::string timestr = str_utils::formatTime(time);
			nk_label(ctx, timestr.c_str(), NK_TEXT_ALIGN_RIGHT | NK_TEXT_ALIGN_BOTTOM);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);
		nk_style_pop_style_item(ctx);
	}

	void displayHearts(int w, int h, int health, int maxHealth, float currentTime) {
		if(health <= 0)
			return;

		const float HEART_SIZE = 48.0f;

		float zoom = getUiZoomValue(w, h);
		setupShaderForUi("flat_sprite_shader", w, h, zoom);
		for(int i = maxHealth - 1; i >= 0; i--) {
			glm::vec2 pos = gui::getTopLeft(w, h);
			pos.x += HEART_SIZE * float(i);
			
			// Calculate heart scale
			float scale = 1.0f;
			// 'Pulse' the 'current' heart we are on
			// (kind of like a heartbeat??)
			if(i == health - 1 && health > 1)
				scale = sin(currentTime * M_PI * 0.75f) * 0.1f + 1.1f;
			else if(i == health - 1 && health == 1)
				// Pulse really hard if we're on low health
				scale = sin(currentTime * M_PI) * 0.2f + 1.1f;
			scale *= HEART_SIZE;
		
			// Draw the heart
			selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(0.0f));
			if(i < health)
				displayIcon("heart", Transform(pos, glm::vec2(scale)));
			else
				displayIcon("heart_empty", Transform(pos, glm::vec2(scale)));
		}
	}

	void displayGooBar(int w, int h, float gooBarProgress, float currentTime) {	
		Transform transform;
		float zoom = getUiZoomValue(w, h);
		setupShaderForUi("flat_color_shader", w, h, zoom);
		
		// Outline
		transform = gui::getGooBarTransform(w, h);
		transform.scale += glm::vec2(5.0f);
		displayColorRect(transform, Color(0.0f, 0.75f, 0.0f, 0.5f));
		
		// Display background
		transform = gui::getGooBarTransform(w, h);
		displayColorRect(transform, Color(0.0f, 0.25f, 0.0f, 0.5f));
		
		// Progress bar
		glm::vec2 progress = transform.scale;
		progress.x *= gooBarProgress;
		glm::vec2 progressOffset = glm::vec2((-transform.scale.x + progress.x) / 2.0f, 0.0f);
		transform = Transform(transform.pos + progressOffset, progress);
		displayColorRect(transform, Color(0.2f, 1.0f, 0.2f, 0.3f));
		
		// Goo bomb icon
		float scale = 1.0f;
		if(gooBarProgress >= 1.0f)
			scale = sin(currentTime * M_PI * 1.5f) * 0.1f + 1.1f;
		scale *= 56.0f;
		setupShaderForUi("flat_sprite_shader", w, h, zoom);
		transform = gui::getGooBarTransform(w, h);
		glm::vec2 iconPos = transform.pos + glm::vec2(transform.scale.x / 2.0f, 6.0f);
		Transform gooBombTransform = Transform(iconPos, glm::vec2(scale), -20.0f);
		selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(0.0f));
		displayIcon("goo_bomb_icon", gooBombTransform);
	}

	UiZoom getUiZoom(int w, int h) {
		if(w < float(DEFAULT_WIDTH) * 0.5f && h < float(DEFAULT_HEIGHT) * 0.5f)
			return VERY_SMALL;
		else if(w < float(DEFAULT_WIDTH) * 0.75f && h < float(DEFAULT_HEIGHT) * 0.75f)
			return SMALL;
		else if(w > float(DEFAULT_WIDTH) * 1.25f && h > float(DEFAULT_HEIGHT) * 1.25f)
			return LARGE;
		return NORMAL;
	}

	float getUiZoomValue(UiZoom zoom) {
		switch(zoom) {
		case VERY_SMALL:
			return 0.4f;
		case SMALL:
			return 0.75f;
		case NORMAL:
			return 1.0f;
		case LARGE:
			return 1.4f;
		}

		return 1.0f;
	}

	float getUiZoomValue(int w, int h) {
		return getUiZoomValue(getUiZoom(w, h));
	}

	bool loadTranslation(const char *path) {
		std::vector<impfile::Entry> entries = impfile::parseFile(path);
		translations.clear();
		if(entries.empty())
			return false;
		for(const auto &entry : entries)
			for(const auto &var : entry.variables)
				translations.insert(var);
		return true;
	}

	bool textExists(const std::string &key) {
		return translations.count(key) > 0;
	}

	std::string getText(const std::string &key) {
		if(translations.count(key))
			return translations.at(key);
		return key;
	}

	glm::vec2 getTopLeft(int w, int h) {
		float zoom = getUiZoomValue(w, h);
		float x = -float(w) / 2.0f * 1.0f / zoom + 32.0f;
		float y = float(h) / 2.0f * 1.0f / zoom - 32.0f;
		return glm::vec2(x, y);
	}

	glm::vec2 getBottom(int w, int h) {
		float zoom = getUiZoomValue(w, h);
		return glm::vec2(0.0f, -float(h) / 2.0f * 1.0f / zoom);
	}

	Transform getGooBarTransform(int w, int h) {
		float zoom = getUiZoomValue(w, h);
		float gooBarWidth = float(w) * 0.6f;
		float gooBarHeight = gooBarWidth * 0.03f;
		glm::vec2 size = glm::vec2(gooBarWidth, gooBarHeight) / zoom;
		glm::vec2 offset = glm::vec2(0.0f, gooBarHeight / 2.0f) / zoom 
			+ glm::vec2(0.0f, 20.0f) * zoom;
		return Transform(gui::getBottom(w, h) + offset, size);
	}

	Menu generatePauseMenu() {
		return {
			{ .text = getText("resume_game"), .action = "resume" },
			{ .text = getText("menu_settings"), .action = "settings" },
			{ .text = getText("end_run"), .action = "end_run" },
		};
	}

	Menu generateGameOverMenu() {
		return {
			{ .text = getText("quick_restart"), .action = "quick_restart" },
			{ .text = getText("escape_pod"), .action = "escape_pod" },
			{ .text = getText("game_over_main_menu"), .action = "main_menu" },
		};
	}

	std::pair<int, std::string> interactWithMenu(const Menu &menu, int selected) {
		if(getKeyInputState(GLFW_KEY_UP) == JUST_PRESSED)
			selected--;
		if(getKeyInputState(GLFW_KEY_DOWN) == JUST_PRESSED)
			selected++;
		if(selected < 0)
			selected = menu.size() - 1;
		else if(selected >= menu.size())
			selected = 0;

		std::string action = "";
		if((getKeyInputState(GLFW_KEY_Z) == JUST_PRESSED ||
			getKeyInputState(GLFW_KEY_ENTER) == JUST_PRESSED))
			action = menu.at(selected).action;
		return { selected, action };
	}

	void setMenuTitle(const std::string &title) {
		menuTitle = title;
	}
	
	void resetMenuTitle() {
		menuTitle = "menu";
	}

	void displayMenu(
		nk_context *ctx,
		const Menu &menu,
		int selected,
		struct nk_rect rect,
		nk_flags align,
		nk_flags flags,
		UiZoom zoom,
		const char *const selectedFormat
	) {
		float zoomValue = getUiZoomValue(zoom);
		nk_style* s = &ctx->style;
		nk_style_push_style_item(ctx, &s->window.fixed_background, gui::TRANSPARENT);
		const float PADDING = 16.0f * zoomValue;
		const float ICON_SZ = 48.0f * zoomValue;
		if(nk_begin(ctx, menuTitle.c_str(), rect, NK_WINDOW_NO_SCROLLBAR | flags)) {
			gui::setLargeFont(ctx, zoom);
			nk_layout_row_static(ctx, 32.0f * zoomValue, rect.w, 1);
			int index = 0;
			for(const auto &element : menu) {
				std::string text = element.text;
				if(index == selected) {
					char selectedText[256];
					snprintf(selectedText, 255, selectedFormat, text.c_str());
					ctx->style.text.color = nk_rgb(96, 212, 36);
					nk_label(ctx, selectedText, align);
				}
				else {
					ctx->style.text.color = nk_rgb(255, 255, 255);
					nk_label(ctx, text.c_str(), align);
				}
				index++;
			}
			FONTS->popFont(ctx);
		}
		nk_end(ctx);
		nk_style_pop_style_item(ctx);
	}

	void ConfirmationMenu::show(const std::string &prompt) {
		menu = {
			{ .text = getText("confirm_no"), .action = "no" },
			{ .text = getText("confirm_yes"), .action = "yes" },
		};
		confirmationPrompt = prompt;
		visible = true;
		selected = 0;
	}

	bool ConfirmationMenu::canEnd(ConfirmAction action) {
		return action != WAIT;
	}

	void ConfirmationMenu::end(ConfirmAction action) {
		switch(action) {
		case YES:
			confirmAction();
			break;
		case NO:
			denyAction();
			break;
		default:
			break;
		}
		visible = false;
	}

	ConfirmationMenu::ConfirmAction ConfirmationMenu::interact() {
		if(!visible)
			return WAIT;
		if(isPressed(getKeyInputState(GLFW_KEY_ESCAPE))) {
			visible = false;
			return WAIT;
		}
		auto menuInteraction = interactWithMenu(menu, selected);
		selected = menuInteraction.first;
		std::string menuAction = menuInteraction.second;
		if(menuAction == "yes")
			return YES;
		else if(menuAction == "no")
			return NO;
		return WAIT;
	}

	void ConfirmationMenu::display(nk_context *ctx, int w, int h) const {
		nk_style* s = &ctx->style;
		UiZoom zoom = getUiZoom(w, h);

		// Background
		const nk_style_item background = nk_style_item_color(nk_rgba(50, 50, 50, 180));
		nk_style_push_style_item(ctx, &s->window.fixed_background, background);
		nk_begin(ctx, "confirm_background", nk_rect(0, 0, w, h), 
			NK_WINDOW_NO_SCROLLBAR);
		nk_end(ctx);
		nk_style_pop_style_item(ctx);

		// Prompt
		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);
		if(nk_begin(ctx, "confirm_prompt", nk_rect(0, 0, w, h), NK_WINDOW_NO_SCROLLBAR)) {		
			ctx->style.text.color = nk_rgb(255, 255, 255);
			setLargeFont(ctx, zoom);
			nk_layout_row_static(ctx, float(h) * 0.4f, float(w), 1);
			nk_label(ctx, confirmationPrompt.c_str(), NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);
		nk_style_pop_style_item(ctx);

		struct nk_rect menuRect = nk_rect(0, float(h) * 0.5f, w, float(h) * 0.5f);
		displayMenu(ctx, menu, selected, menuRect,
			NK_TEXT_ALIGN_CENTERED, 0, zoom, "> %s <");
	}
}
