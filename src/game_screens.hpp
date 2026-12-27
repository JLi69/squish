#pragma once

enum GameScreen {
	GAME,
	MAIN_MENU,
	CREDITS,
	SETTINGS_SCREEN,
};

#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glad/glad.h>
#include "nk.h"
#include <nuklear/nuklear_glfw_gl3.h>
#include "game.hpp"

void cutscene(GLFWwindow *window, nk_context *ctx, nk_glfw *glfw);
std::string mainMenu(GLFWwindow *window, Game &game, nk_context *ctx, nk_glfw *glfw);
void creditsScreen(GLFWwindow *window, Game &game, nk_context *ctx, nk_glfw *glfw);
void storeWindowInfo(GLFWwindow *window);
void settingsScreen(GLFWwindow *window, Game &game, nk_context *ctx, nk_glfw *glfw);
void mapScreen(GLFWwindow *window, Game &game, nk_context *ctx, nk_glfw *glfw);
