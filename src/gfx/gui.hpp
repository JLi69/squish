#pragma once

#define NK_INCLUDE_FIXED_TYPES
#define NK_INCLUDE_STANDARD_IO
#define NK_INCLUDE_STANDARD_VARARGS
#define NK_INCLUDE_DEFAULT_ALLOCATOR
#define NK_INCLUDE_VERTEX_BUFFER_OUTPUT
#define NK_INCLUDE_FONT_BAKING
#define NK_INCLUDE_DEFAULT_FONT
#define NK_KEYSTATE_BASED_INPUT
#include <nuklear/nuklear.h>
#include <string>

namespace gui {
	enum UiZoom {
		VERY_SMALL,
		SMALL,
		NORMAL,
		LARGE,
	};

	const nk_style_item TRANSPARENT = nk_style_item_color(nk_rgba(0, 0, 0, 0));

	void setTitleFont(nk_context *ctx, UiZoom zoom);
	void setRegularFont(nk_context *ctx, UiZoom zoom);
	UiZoom getUiZoom(int w, int h);
	float getUiZoomValue(int w, int h);

	void displayPauseMenu(nk_context *ctx, int w, int h);
	void displayGameOver(nk_context *ctx, int w, int h);
	void displayInteractText(nk_context *ctx, int w, int h, const std::string &text);

	bool loadTranslation(const char *path);
	std::string getText(const std::string &key);
}
