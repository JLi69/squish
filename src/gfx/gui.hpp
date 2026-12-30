#pragma once

#include "nk.h"
#include <string>
#include <glm/glm.hpp>
#include "display.hpp"
#include <functional>

namespace gui {
	enum UiZoom {
		VERY_SMALL,
		SMALL,
		NORMAL,
		LARGE,
	};

	const nk_style_item TRANSPARENT = nk_style_item_color(nk_rgba(0, 0, 0, 0));
	void setTitleFont(nk_context *ctx, UiZoom zoom);
	void setLargeFont(nk_context *ctx, UiZoom zoom);
	void setRegularFont(nk_context *ctx, UiZoom zoom);
	void setSmallFont(nk_context *ctx, UiZoom zoom);
	UiZoom getUiZoom(int w, int h);
	float getUiZoomValue(UiZoom zoom);
	float getUiZoomValue(int w, int h);

	void displayPauseMenu(nk_context *ctx, int w, int h, int selected);
	void displayGameOver(nk_context *ctx, int w, int h, int selected, float time, int score, bool endOfDemo);
	void displayInteractText(nk_context *ctx, int w, int h, const std::string &text, Color color);
	void displayControls(nk_context *ctx, int w, int h);
	void displayObjective(nk_context *ctx, int w, int h, const std::string &text);
	void displayGooBarLabel(nk_context *ctx, int w, int h, float progress);
	void displayTransition(nk_context * ctx, int w, int h, float transition);
	void displayTimer(nk_context * ctx, int w, int h, float time);

	void displayHearts(int w, int h, int health, int maxHealth, float currentTime);
	void displayGooBar(int w, int h, float gooBarProgress, float currentTime);

	bool loadTranslation(const char *path);
	bool textExists(const std::string &key);
	std::string getText(const std::string &key);

	// Anchors to place GUI items
	glm::vec2 getTopLeft(int w, int h);
	glm::vec2 getBottom(int w, int h);

	// Positions/sizes of GUI elements
	Transform getGooBarTransform(int w, int h);
	struct nk_vec2 screenPosToNk(glm::vec2 pos);

	struct MenuElement {
		std::string text, action;
	};
	
	typedef std::vector<MenuElement> Menu;

	Menu generatePauseMenu();
	Menu generateGameOverMenu();

	// Returns a pair,
	// the index of the element selected
	// and any action taken with the menu
	std::pair<int, std::string> interactWithMenu(const Menu &menu, int selected);
	void setMenuTitle(const std::string &title);
	void resetMenuTitle();
	void displayMenu(
		nk_context *ctx, 
		const Menu &menu, 
		int selected, 
		struct nk_rect rect,
		nk_flags align,
		nk_flags flags,
		UiZoom zoom,
		const char *const selectedFormat
	);

	struct ConfirmationMenu {
		enum ConfirmAction {
			YES,
			NO,
			WAIT
		};
		std::function<void()> confirmAction;
		std::function<void()> denyAction;
		std::string confirmationPrompt = "";
		int selected = 0;
		bool visible = false;
		Menu menu;
		void show(const std::string &prompt);
		static bool canEnd(ConfirmAction action);
		void end(ConfirmAction action);
		ConfirmAction interact();
		void display(nk_context *ctx, int w, int h) const;
	};
}
