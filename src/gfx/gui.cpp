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

	void displayPauseMenu(nk_context *ctx, int w, int h) {
		nk_style* s = &ctx->style;
		UiZoom zoom = getUiZoom(w, h);
		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);

		float offset = 6.0f * getUiZoomValue(w, h);
		if(nk_begin(ctx, "pause_shadow", nk_rect(offset, offset, w, h), NK_WINDOW_NO_SCROLLBAR)) {		
			ctx->style.text.color = nk_rgb(180, 180, 180);
			setTitleFont(ctx, zoom);
            nk_layout_row_static(ctx, float(h) * 0.4f, float(w), 1);
			nk_label(ctx, getText("pause_title").c_str(), NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);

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
}
