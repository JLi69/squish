#include "gui.hpp"
#include "assets.hpp"
#include "app.hpp"
#include <unordered_map>

static std::unordered_map<std::string, std::string> translations;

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

	void displayPauseMenu(nk_context *ctx, int w, int h) {
		nk_style* s = &ctx->style;
		UiZoom zoom = getUiZoom(w, h);
		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);

		const nk_style_item background = nk_style_item_color(nk_rgba(50, 50, 50, 180));
		nk_style_push_style_item(ctx, &s->window.fixed_background, background);
		nk_begin(ctx, "pause_background", nk_rect(0, 0, w, h), NK_WINDOW_NO_SCROLLBAR);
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
	}

	void displayGameOver(nk_context *ctx, int w, int h) {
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
		}	

		nk_end(ctx);
		nk_style_pop_style_item(ctx);
	}

	void displayInteractText(nk_context *ctx, int w, int h, const std::string &text) {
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
		if(nk_begin(ctx, "interact", nk_rect(0, 0, w, h), NK_WINDOW_NO_SCROLLBAR)) {	
			ctx->style.text.color = nk_rgb(255, 255, 255);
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
			getText("interact"),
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

	void displayTransition(nk_context * ctx, int w, int h, float transition) {	
		nk_style* s = &ctx->style;
		int alpha = int((1.0f - transition) * 255.0f);
		nk_style_item background = nk_style_item_color(nk_rgba(0, 0, 0, alpha));
		nk_style_push_style_item(ctx, &s->window.fixed_background, background);
		nk_begin(ctx, "transition", nk_rect(0, 0, w, h), NK_WINDOW_NO_SCROLLBAR);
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

	float getUiZoomValue(int w, int h) {
		switch(getUiZoom(w, h)) {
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
}
