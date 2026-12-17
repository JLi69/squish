#include "gui.hpp"
#include "assets.hpp"
#include "app.hpp"
#include <unordered_map>

static std::unordered_map<std::string, std::string> translations;

namespace gui {
	void displayPauseMenu(nk_context *ctx, int w, int h) {
		nk_style* s = &ctx->style;
		nk_style_push_style_item(ctx, &s->window.fixed_background, TRANSPARENT);
		if(nk_begin(ctx, "pause", nk_rect(0, 0, w, h), NK_WINDOW_NO_SCROLLBAR)) {		
			ctx->style.text.color = nk_rgb(255, 255, 255);
			FONTS->pushFont(ctx, "title_font");
            nk_layout_row_static(ctx, float(h) * 0.4f, float(w), 1);
			nk_label(ctx, getText("pause_title").c_str(), NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);

			FONTS->pushFont(ctx, "regular_32pt");
			nk_layout_row_static(ctx, float(h) * 0.25f, float(w), 1);
			nk_label(ctx, getText("unpause_text").c_str(), NK_TEXT_ALIGN_TOP | NK_TEXT_ALIGN_CENTERED);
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
