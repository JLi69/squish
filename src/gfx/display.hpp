#pragma once

#include "tilemap_gfx.hpp"
#include "shader.hpp"
#include "sprite.hpp"
#include "particles.hpp"

const float DEFAULT_ZOOM = 0.175f;

struct Transform {
	glm::vec2 pos = glm::vec2(0.0f);
	glm::vec2 scale = glm::vec2(1.0f);
	float rotation = 0.0f;
	float z = -1.0f; // z value, by default draw on top

	Transform() {}
	Transform(glm::vec2 p);
	Transform(glm::vec2 p, glm::vec2 s);
	Transform(glm::vec2 p, glm::vec2 s, float r);

	glm::mat4 getMat() const;
};

struct BoundingRectangle {
	glm::vec2 botLeft, topRight;
	BoundingRectangle(glm::vec2 botLeftPos, glm::vec2 topRightPos);
	bool insideCameraView(const glm::mat4 &windowCamMat) const;
};

// Returns the z index of a sprite based on the maximum and minimum y coordinates
float getZFromY(float y, float topy, float boty);

// Activates the shader that we want to use and also feeds in the window matrix
// as a uniform to the shader
void setupShader(const std::string &shader, int w, int h, float zoom);
void setupShaderForUi(const std::string &shader, int w, int h, float zoom);
void setupShaderCam(const std::string &shader, int w, int h, float zoom, const glm::mat4 &camMat);
void selectTexture(const std::string &shader, glm::vec2 scale, glm::vec2 offset);

// Dispays a single chunk vao
void displayChunk(const gfx::Vao &tileVao, ShaderProgram &shader, glm::vec2 offset, float z);
// Displays the tiles in a level
int displayLevel(const TileVaos &tileVaos, const glm::mat4 &windowCamMat);
// Displays a sprite at a position (along with a shadow beneath the sprite)
bool displaySprite(
	const Sprite &sprite,
	glm::vec2 pos, 
	const Level &level, 
	const glm::mat4 &windowCamMat
);
// Displays a sprite with no shading or shadow
bool displayFlatSprite(
	const Sprite &sprite,
	glm::vec2 pos, 
	const Level &level, 
	const glm::mat4 &windowCamMat
);
// Displays a 2D sprite at a fixed z location
bool displaySprite2D(const Sprite &sprite, glm::vec2 pos, const glm::mat4 &windowCamMat, float z = -1.0f);
// Displays a particle
bool displayParticle(
	const Particle &particle,
	const Level &level,
	const glm::mat4 &windowCamMat
);
// Displays an icon
void displayIcon(const std::string &texture, const Transform &transform);
// Displays a color rectangle
void displayColorRect(const Transform &transform, Color color);
// Displays an unsigned integer
void displayUint(const Transform &transform, Color color, unsigned int val);
