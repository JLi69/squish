#include "gui.hpp"
#include "assets.hpp"

namespace gui {
	void displayPauseMenu(nk_context *ctx, int w, int h) {
		nk_style* s = &ctx->style;
		nk_style_push_style_item(ctx, &s->window.fixed_background, nk_style_item_color(nk_rgba(0, 0, 0, 0)));
		if(nk_begin(ctx, "pause", nk_rect(0, 0, w, h), NK_WINDOW_NO_SCROLLBAR)) {		
			ctx->style.text.color = nk_rgb(255, 255, 255);
			FONTS->pushFont(ctx, "title_font");
            nk_layout_row_static(ctx, float(h) * 0.4f, float(w), 1);
			nk_label(ctx, "PAUSED", NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);

			FONTS->pushFont(ctx, "regular_32pt");
			nk_layout_row_static(ctx, float(h) * 0.25f, float(w), 1);
			nk_label(ctx, "Press ESC to unpause.", NK_TEXT_ALIGN_TOP | NK_TEXT_ALIGN_CENTERED);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);
		nk_style_pop_style_item(ctx);
	}
}
