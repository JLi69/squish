#include "game_screens.hpp"
#include "app.hpp"
#include "audio.hpp"
#include "assets.hpp"
#include "tilemap_gfx.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Convert tiles to solid colors
// TODO: Temporary test colors for now, replace later
typedef std::unordered_map<uint16_t, nk_color> ColorMap;
const nk_color DEFAULT_TILE_COLOR = nk_rgb(255, 255, 255);
const nk_color BLACK = nk_rgb(0, 0, 0);

static nk_color getTileColor(Tile tile, const ColorMap &tileColors) {
	if(tileColors.count(tile.tileId))
		return tileColors.at(tile.tileId);
	return DEFAULT_TILE_COLOR;
}

static ColorMap generateColorMap() {
	return {
		{ tile("dirt").tileId, nk_rgb(0x65, 0x43, 0x22) },
		{ tile("goo_ore").tileId, nk_rgb(0x65, 0x43, 0x22) },
		{ tile("crate").tileId, nk_rgb(0x65, 0x43, 0x22) },
		
		{ tile("teleporter").tileId, nk_rgb(0xd7, 0x8f, 0xff) },
		{ tile("inactive_teleporter").tileId, nk_rgb(0xd7, 0x8f, 0xff) },
		{ tile("purple_energy_block").tileId, nk_rgb(0xd7, 0x8f, 0xff) },
		
		{ tile("brick").tileId, nk_rgb(0x44, 0x44, 0x44) },
		{ tile("stone_floor").tileId, nk_rgb(0x70, 0x70, 0x70) },
		{ tile("stone").tileId, nk_rgb(0x70, 0x70, 0x70) },

		{ tile("free_item").tileId, nk_rgb(0xff, 0xff, 0x0) },
		{ tile("item").tileId, nk_rgb(0x0, 0x0, 0xaa) },
	};
}

struct TexData {
	std::vector<unsigned char> data;
	int w, h;

	TexData(const Level &level, const ColorMap &tileColors) {
		w = level.getWidth();
		h = level.getHeight();
		data.reserve(w * h * 3);	

		for(int y = level.getBottomY(); y <= level.getTopY(); y++) {
			for(int x = level.getLeftX(); x <= level.getRightX(); x++) {
				// Tile not revealed yet, do not show
				if(!level.getDiscovered(x, y)) {
					data.push_back(0);
					data.push_back(0);
					data.push_back(0);
					data.push_back(255);
					continue;
				}

				Tile wallTile = level.getWallTile(x, y);

				// Check to make sure that the wall is exposed
				bool exposed = false;
				for(int dx = -1; dx <= 1; dx++) {
					for(int dy = -1; dy <= 1; dy++) {
						if(level.getWallTile(x + dx, y + dy).isEmpty()) {
							exposed = true;
							break;
						}
					}
				}

				// Not exposed, set it to be a black tile
				if(!exposed) {
					data.push_back(0);
					data.push_back(0);
					data.push_back(0);
					data.push_back(255);
					continue;
				}

				// No wall tile, use floor tile instead
				if(wallTile.isEmpty()) {
					Tile floorTile = level.getFloorTile(x, y);
					nk_color col;
					// No floor tile? Just add a black space instead
					if(floorTile.isEmpty())
						col = BLACK;
					else
						col = getTileColor(floorTile, tileColors);
					data.push_back((unsigned char)(float(col.r * FLOOR_SHADING)));
					data.push_back((unsigned char)(float(col.g * FLOOR_SHADING)));
					data.push_back((unsigned char)(float(col.b * FLOOR_SHADING)));
					data.push_back(255);
					continue;
				}

				// Otherwise add the color of the wall tile
				nk_color col = getTileColor(wallTile, tileColors);
				data.push_back((unsigned char)col.r);
				data.push_back((unsigned char)col.g);
				data.push_back((unsigned char)col.b);
				data.push_back(255);
			}
		}

		assert(4 * w * h == data.size());
	}
};

static void displayMapGui(nk_context *ctx, int w, int h) {
	nk_style* s = &ctx->style;
	gui::UiZoom zoom = gui::getUiZoom(w, h);
	float zoomVal = gui::getUiZoomValue(w, h);
	nk_style_push_style_item(ctx, &s->window.fixed_background, gui::TRANSPARENT);
	const float PADDING = 16.0f * zoomVal;
	if(nk_begin(ctx, "map", nk_rect(PADDING, PADDING, w - 2.0f * PADDING, h - 2.0f * PADDING), 
		NK_WINDOW_NO_SCROLLBAR)) {		
		ctx->style.text.color = nk_rgb(255, 255, 255);
		gui::setLargeFont(ctx, zoom);
		nk_layout_row_static(ctx, 48.0f * zoomVal, float(w), 1);
		nk_label(ctx, gui::getText("map_title").c_str(), NK_TEXT_ALIGN_LEFT);
		FONTS->popFont(ctx);
		gui::setSmallFont(ctx, zoom);
		nk_label(ctx, gui::getText("map_instructions").c_str(), NK_TEXT_ALIGN_LEFT);
		FONTS->popFont(ctx);
	}
	nk_end(ctx);
	nk_style_pop_style_item(ctx);
}

void mapScreen(GLFWwindow *window, Game &game, nk_context *ctx, nk_glfw *glfw) {
	Camera2D camera;
	float dt = 0.0f;
	updateInputStates();

	// Set up the texture for the map
	ColorMap tileColors = generateColorMap();
	const Level &level = game.getLevel();
	TexData tex = TexData(level, tileColors);
	unsigned int mapTextureId;
	glGenTextures(1, &mapTextureId);
	glBindTexture(GL_TEXTURE_2D, mapTextureId);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glTexImage2D(
		GL_TEXTURE_2D,
		0,
		GL_RGBA,
		tex.w,
		tex.h,
		0,
		GL_RGBA,
		GL_UNSIGNED_BYTE, 
		&tex.data[0]
	);	

	constexpr float START_ZOOM = 0.5f;
	constexpr float MIN_ZOOM = 0.2f;
	constexpr float MAX_ZOOM = 1.0f;
	constexpr float ZOOM_STEP = 1.1f;
	constexpr float ZOOM_PER_PIXEL = 0.05f;
	float zoom = START_ZOOM;
	float resolution = float(tex.h) / float(tex.w);
	constexpr float ZOOM_RATE = 0.1f;
	float centerx = 0.0f, centery = 0.0f;
	constexpr float MOVE_SPEED = 3.0f;
	
	// Calculate the player position
	int playerx = game.getPlayer().x, playery = game.getPlayer().y;
	float width = float(level.getWidth()), height = float(level.getHeight());
	float normalizedX = float(playerx - level.getLeftX() + 0.5f) / width * 2.0f - 1.0f;
	float normalizedY = float(playery - level.getBottomY() + 0.5f) / height * 2.0f - 1.0f;
	// Center the map on the player's position
	centerx = normalizedX * zoom * (float(tex.w) * ZOOM_PER_PIXEL) / 2.0f;
	centery = normalizedY * zoom * (float(tex.h) * ZOOM_PER_PIXEL) / 2.0f;

	while(!glfwWindowShouldClose(window)) {	
		float begin = glfwGetTime();

		// Leave map screen	
		if(getKeyInputState(GLFW_KEY_ESCAPE) == JUST_PRESSED
			|| getKeyInputState(GLFW_KEY_M) == JUST_PRESSED)
			break;

		// Zoom in/out
		float rate = 1.0f;
		if(isPressed(getKeyInputState(GLFW_KEY_Z)))
			rate *= std::pow(ZOOM_STEP, dt / ZOOM_RATE);
		if(isPressed(getKeyInputState(GLFW_KEY_X)))
			rate /= std::pow(ZOOM_STEP, dt / ZOOM_RATE);
		float prevZoom = zoom;
		zoom *= rate;
		zoom = std::max(std::min(zoom, MAX_ZOOM), MIN_ZOOM);
		rate = zoom / prevZoom;
		centerx *= rate;
		centery *= rate;

		// Pan around
		if(isPressed(getKeyInputState(GLFW_KEY_DOWN)))
			centery -= MOVE_SPEED * dt;
		if(isPressed(getKeyInputState(GLFW_KEY_UP)))
			centery += MOVE_SPEED * dt;
		if(isPressed(getKeyInputState(GLFW_KEY_LEFT)))
			centerx -= MOVE_SPEED * dt;
		if(isPressed(getKeyInputState(GLFW_KEY_RIGHT)))
			centerx += MOVE_SPEED * dt;
		float width = 2.0f * zoom / START_ZOOM;
		float height = width * resolution;
		centerx = std::min(std::max(centerx, -width), width);
		centery = std::min(std::max(centery, -height), height);

		int w, h;
		glfwGetWindowSize(window, &w, &h);

		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glm::mat4 camMat = camera.getMat();
		glm::mat4 windowMat = calculateWindowMat(w, h, START_ZOOM);
		glm::mat4 windowCamMat = windowMat * camMat;
		VAOS->bind("quad");
		ShaderProgram &spriteShader = SHADERS->getShader("flat_sprite_shader");
		setupShaderCam("flat_sprite_shader", w, h, START_ZOOM, camMat);

		glm::mat4 transform = glm::mat4(1.0f);
		transform = glm::translate(transform, glm::vec3(-centerx, -centery, 0.0f));
		float scale = zoom * (float(tex.w) * ZOOM_PER_PIXEL);
		transform = glm::scale(transform, glm::vec3(scale, scale * resolution, 1.0f));

		// Display the map
		spriteShader.use();
		spriteShader.uniformBool("flipVert", false);	
		spriteShader.uniformMat4x4("transform", transform);
		spriteShader.uniformVec4("color", colors::WHITE);
		spriteShader.uniformVec2("colorScale", glm::vec2(0.0f));
		spriteShader.uniformVec2("colorOffset", glm::vec2(0.0f));
		spriteShader.uniformBool("useColorTexture", false);
		selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(0.0f));
		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, mapTextureId);
		VAOS->draw();

		// Display the location marker
		glm::vec2 pos = glm::vec2(-centerx, -centery + 0.1f);
		pos += glm::vec2(normalizedX, normalizedY * resolution) * scale / 2.0f;
		Sprite location;
		location.multColor.a = 0.6f;
		location.spriteTexId = "location";
		location.scale = glm::vec2(0.2f);
		displaySprite2D(location, pos, windowCamMat);

		nk_glfw3_new_frame(glfw);
		displayMapGui(ctx, w, h);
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

	// Clean up
	glDeleteTextures(1, &mapTextureId);
	updateInputStates();
}
