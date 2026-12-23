#include "display.hpp"
#include "assets.hpp"
#include "app.hpp"
#include "colors.hpp"
#include <glm/gtc/matrix_transform.hpp>

Transform::Transform(glm::vec2 p) {
	pos = p;
}

Transform::Transform(glm::vec2 p, glm::vec2 s) {
	pos = p;
	scale = s;
}

Transform::Transform(glm::vec2 p, glm::vec2 s, float r) {
	pos = p;
	scale = s;
	rotation = r;
}

glm::mat4 Transform::getMat() const {
	glm::mat4 transform = glm::mat4(1.0f);
	transform = glm::translate(transform, glm::vec3(pos, z));
	transform = glm::scale(transform, glm::vec3(scale, 1.0f));
	transform = glm::rotate(
		transform,
		glm::radians(rotation), 
		glm::vec3(0.0f, 0.0f, 1.0f)
	);
	return transform;
}

BoundingRectangle::BoundingRectangle(glm::vec2 botLeftPos, glm::vec2 topRightPos) {
	botLeft = botLeftPos;
	topRight = topRightPos;
}

bool BoundingRectangle::insideCameraView(const glm::mat4 &windowCamMat) const {
	glm::vec2 BOT_LEFT_CAMERA_VIEW = glm::vec2(-1.0f, -1.0f);
	glm::vec2 TOP_RIGHT_CAMERA_VIEW = glm::vec2(1.0f, 1.0f);
	glm::vec2 windowCamBotLeft = windowCamMat * glm::vec4(botLeft, 0.0f, 1.0f);
	glm::vec2 windowCamTopRight = windowCamMat * glm::vec4(topRight, 0.0f, 1.0f);
	return windowCamBotLeft.x <= TOP_RIGHT_CAMERA_VIEW.x
		&& windowCamBotLeft.y <= TOP_RIGHT_CAMERA_VIEW.y
		&& windowCamTopRight.x >= BOT_LEFT_CAMERA_VIEW.x
		&& windowCamTopRight.y >= BOT_LEFT_CAMERA_VIEW.y;
}

float getZFromY(float y, float topy, float boty) {
	return (y - topy) / float(topy - boty);
}

void setupShader(const std::string &shader, int w, int h, float zoom) {
	ShaderProgram &shaderProgram = SHADERS->getShader(shader);
	shaderProgram.use();
	glm::mat4 windowMat = calculateWindowMat(float(w), float(h), zoom);
	shaderProgram.uniformMat4x4("windowMat", windowMat);
}

void setupShaderForUi(const std::string &shader, int w, int h, float zoom) {
	glm::mat4 windowMat = glm::scale(
		glm::mat4(1.0f),
		glm::vec3(
			2.0f / float(w) * zoom, 
			2.0f / float(h) * zoom, 
			1.0f
		)
	);

	ShaderProgram &shaderProgram = SHADERS->getShader(shader);
	shaderProgram.use();
	shaderProgram.uniformMat4x4("windowMat", windowMat);
}

void setupShaderCam(const std::string &shader, int w, int h, float zoom, const glm::mat4 &camMat) {
	ShaderProgram &shaderProgram = SHADERS->getShader(shader);
	shaderProgram.use();
	glm::mat4 windowMat = calculateWindowMat(float(w), float(h), zoom);
	shaderProgram.uniformMat4x4("windowMat", windowMat * camMat);
}

void selectTexture(const std::string &shader, glm::vec2 scale, glm::vec2 offset) {
	ShaderProgram &shaderProgram = SHADERS->getShader(shader);
	shaderProgram.use();
	shaderProgram.uniformVec2("scale", scale);
	shaderProgram.uniformVec2("offset", offset);
}

void displayChunk(const gfx::Vao &tileVao, ShaderProgram &shader, glm::vec2 offset, float z) {
	tileVao.bind();
	shader.uniformFloat("z", z);
	shader.uniformVec2("offset", offset);
	glDrawElements(GL_TRIANGLES, tileVao.vertcount, GL_UNSIGNED_INT, 0);
}

int displayLevel(const TileVaos &tileVaos, const glm::mat4 &windowCamMat) {
	ShaderProgram &tileShader = SHADERS->getShader("tile_shader");
	TEXTURES->bindTexture("tiles", GL_TEXTURE0);	
	tileShader.uniformVec2("textureScale", glm::vec2(16.0f, 16.0f));
	int chunksDrawn = 0;
	// Draw level
	for(const auto &tileVao : tileVaos) {
		const std::pair<int, int> &coords = tileVao.first;
		const gfx::Vao &vao = tileVao.second;
		glm::vec2 offset(
			float(coords.first * CHUNK_SIZE),
			float(coords.second * CHUNK_SIZE)
		);

		// Check if the chunk is inside the camera and if it is not,
		// don't draw it
		glm::vec2 topLeft = offset - glm::vec2(1.0f, 1.0f);
		glm::vec2 botRight = offset + glm::vec2(CHUNK_SIZE + 1.0f, CHUNK_SIZE + 1.0f);
		BoundingRectangle boundingRect = BoundingRectangle(topLeft, botRight);
		if(!boundingRect.insideCameraView(windowCamMat))
			continue;

		displayChunk(vao, tileShader, offset, 0.0f);
		chunksDrawn++;
	}

	return chunksDrawn;
}

bool displaySprite(
	const Sprite &sprite,
	glm::vec2 pos,
	const Level &level,
	const glm::mat4 &windowCamMat
) {
	VAOS->bind("quad");
	ShaderProgram &shadowShader = SHADERS->getShader("shadow_shader");
	ShaderProgram &spriteShader = SHADERS->getShader("sprite_shader");

	float displayy = pos.y + sprite.offset.y;
	float boty = displayy - sprite.scale.y / 2.0f;
	float z = getZFromY(boty, float(level.getTopY()), float(level.getBottomY()));
	glm::vec3 displayPos = glm::vec3(pos.x + sprite.offset.x, displayy, z);
	glm::mat4 transform = glm::mat4(1.0f);
	transform = glm::translate(transform, displayPos);
	transform = glm::scale(transform, glm::vec3(sprite.scale, 1.0f));
	transform = glm::rotate(transform, glm::radians(sprite.rotation), glm::vec3(0.0f, 0.0f, 1.0f));

	glm::vec2 botLeft = transform * glm::vec4(-1.0f, -1.0f, 0.0f, 1.0f),
		topRight = transform * glm::vec4(1.0f, 1.0f, 0.0f, 1.0f);
	BoundingRectangle boundingRect(botLeft, topRight);
	if(!boundingRect.insideCameraView(windowCamMat))
		return false;
	
	// Display shadow
	if(sprite.drawShadow) {
		glm::vec2 shadowOffset = sprite.shadowOffset;
		if(sprite.flip)
			shadowOffset.x *= -1.0f;
		glm::vec3 shadowPos = glm::vec3(shadowOffset + pos, 1.0f);
		shadowShader.use();
		glm::mat4 shadowTransform = glm::mat4(1.0f);
		shadowTransform = glm::translate(shadowTransform, shadowPos);
		shadowTransform = glm::scale(shadowTransform, glm::vec3(sprite.shadowScale, 1.0f));
		shadowShader.uniformMat4x4("transform", shadowTransform);
		VAOS->draw();
	}

	// Display the sprite
	spriteShader.use();
	spriteShader.uniformBool("flipVert", sprite.flip);	
	spriteShader.uniformMat4x4("transform", transform);
	spriteShader.uniformVec4("color", sprite.color);
	spriteShader.uniformVec4("multColor", sprite.multColor);
	TEXTURES->bindTexture(sprite.spriteTexId, GL_TEXTURE0);
	VAOS->draw();

	return true;
}

bool displayFlatSprite(
	const Sprite &sprite,
	glm::vec2 pos, 
	const Level &level, 
	const glm::mat4 &windowCamMat
) {
	VAOS->bind("quad");
	ShaderProgram &spriteShader = SHADERS->getShader("flat_sprite_shader");

	float displayy = pos.y + sprite.offset.y;
	float z = getZFromY(pos.y, float(level.getTopY()), float(level.getBottomY()));
	glm::vec3 displayPos = glm::vec3(pos.x + sprite.offset.x, displayy, z);
	glm::mat4 transform = glm::mat4(1.0f);
	transform = glm::translate(transform, displayPos);
	transform = glm::scale(transform, glm::vec3(sprite.scale, 1.0f));
	transform = glm::rotate(transform, glm::radians(sprite.rotation), glm::vec3(0.0f, 0.0f, 1.0f));

	glm::vec2 botLeft = transform * glm::vec4(-1.0f, -1.0f, 0.0f, 1.0f),
		topRight = transform * glm::vec4(1.0f, 1.0f, 0.0f, 1.0f);
	BoundingRectangle boundingRect(botLeft, topRight);
	if(!boundingRect.insideCameraView(windowCamMat))
		return false;

	// Display the sprite
	spriteShader.use();
	spriteShader.uniformBool("flipVert", sprite.flip);	
	spriteShader.uniformMat4x4("transform", transform);
	spriteShader.uniformVec4("color", sprite.multColor);
	spriteShader.uniformVec2("colorScale", glm::vec2(0.0f));
	spriteShader.uniformVec2("colorOffset", glm::vec2(0.0f));
	spriteShader.uniformBool("useColorTexture", false);
	selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(0.0f));
	TEXTURES->bindTexture(sprite.spriteTexId, GL_TEXTURE0);
	VAOS->draw();

	return true;
}

bool displaySprite2D(const Sprite &sprite, glm::vec2 pos, const glm::mat4 &windowCamMat, float z) {
	VAOS->bind("quad");
	ShaderProgram &spriteShader = SHADERS->getShader("flat_sprite_shader");

	float displayy = pos.y + sprite.offset.y;
	glm::vec3 displayPos = glm::vec3(pos.x + sprite.offset.x, displayy, z);
	glm::mat4 transform = glm::mat4(1.0f);
	transform = glm::translate(transform, displayPos);
	transform = glm::rotate(transform, glm::radians(sprite.rotation), glm::vec3(0.0f, 0.0f, 1.0f));
	transform = glm::scale(transform, glm::vec3(sprite.scale, 1.0f));

	// Display the sprite
	spriteShader.use();
	spriteShader.uniformBool("flipVert", sprite.flip);	
	spriteShader.uniformMat4x4("transform", transform);
	spriteShader.uniformVec4("color", sprite.multColor);
	spriteShader.uniformVec2("colorScale", glm::vec2(0.0f));
	spriteShader.uniformVec2("colorOffset", glm::vec2(0.0f));
	spriteShader.uniformBool("useColorTexture", false);
	selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(0.0f));
	TEXTURES->bindTexture(sprite.spriteTexId, GL_TEXTURE0);
	VAOS->draw();

	return true;
}

bool displayParticle(const Particle &particle, const Level &level, const glm::mat4 &windowCamMat) {
	VAOS->bind("quad");
	ShaderProgram &spriteShader = SHADERS->getShader("flat_sprite_shader");
	ShaderProgram &shadowShader = SHADERS->getShader("shadow_shader");

	float displayy = particle.position.y + particle.sprite.offset.y;
	float z;
	if(particle.sprite.onTop)
		z = particle.z;
	else
		z = getZFromY(
			particle.floory - particle.sprite.scale.y / 2.0f,
			float(level.getTopY()), 
			float(level.getBottomY())
		);
	glm::vec3 displayPos = glm::vec3(particle.position.x + particle.sprite.offset.x, displayy, z);
	glm::mat4 transform = glm::mat4(1.0f);
	transform = glm::translate(transform, displayPos);
	transform = glm::scale(transform, glm::vec3(particle.sprite.scale, 1.0f));	

	glm::vec2 botLeft = transform * glm::vec4(-1.0f, -1.0f, 0.0f, 1.0f),
		topRight = transform * glm::vec4(1.0f, 1.0f, 0.0f, 1.0f);
	BoundingRectangle boundingRect(botLeft, topRight);
	if(!boundingRect.insideCameraView(windowCamMat))
		return false;

	transform = glm::rotate(
		transform,
		glm::radians(particle.sprite.rotation), 
		glm::vec3(0.0f, 0.0f, 1.0f)
	);
	
	// Display shadow
	if(particle.sprite.drawShadow) {
		glm::vec3 shadowPos = glm::vec3(particle.position.x, particle.floory, 1.0f);
		shadowPos += glm::vec3(particle.sprite.shadowOffset, 0.0f);
		shadowShader.use();
		glm::mat4 shadowTransform = glm::mat4(1.0f);
		shadowTransform = glm::translate(shadowTransform, shadowPos);
		shadowTransform = glm::scale(shadowTransform, glm::vec3(particle.sprite.shadowScale, 1.0f));
		shadowShader.uniformMat4x4("transform", shadowTransform);
		VAOS->draw();
	}

	spriteShader.use();
	spriteShader.uniformBool("flipVert", particle.sprite.flip);	
	spriteShader.uniformMat4x4("transform", transform);
	spriteShader.uniformVec4("color", particle.color);
	spriteShader.uniformVec4("multColor", particle.sprite.multColor);
	TEXTURES->bindTexture(particle.sprite.spriteTexId, GL_TEXTURE0);
	
	spriteShader.uniformBool("useColorTexture", !particle.texture.empty());
	if(!particle.texture.empty()) {
		TEXTURES->bindTexture(particle.texture, GL_TEXTURE1);
		spriteShader.uniformVec2("colorScale", particle.textureScale);
		spriteShader.uniformVec2("colorOffset", particle.textureOffset);
	}
	else {
		glActiveTexture(GL_TEXTURE1);
		glBindTexture(GL_TEXTURE_2D, 0);
	}
	
	VAOS->draw();

	return true;
}

void displayIcon(const std::string &texture, const Transform &transform) {
	VAOS->bind("quad");
	ShaderProgram &spriteShader = SHADERS->getShader("flat_sprite_shader");

	spriteShader.use();
	spriteShader.uniformBool("flipVert", false);
	glm::mat4 transformMat = transform.getMat();
	spriteShader.uniformMat4x4("transform", transformMat);
	spriteShader.uniformVec4("color", colors::WHITE);
	spriteShader.uniformVec4("multColor", colors::BLACK);
	spriteShader.uniformBool("useColorTexture", false);
	TEXTURES->bindTexture(texture, GL_TEXTURE0);
	VAOS->draw();
}

void displayColorRect(const Transform &transform, Color color) {
	VAOS->bind("quad");
	ShaderProgram &shader = SHADERS->getShader("flat_color_shader");

	shader.use();
	glm::mat4 transformMat = transform.getMat();
	shader.uniformMat4x4("transform", transformMat);
	shader.uniformVec4("color", color);
	VAOS->draw();
}

void displayUint(const Transform &transform, Color color, unsigned int val) {
	VAOS->bind("quad");
	ShaderProgram &spriteShader = SHADERS->getShader("flat_sprite_shader");

	spriteShader.use();
	spriteShader.uniformBool("flipVert", false);	
	spriteShader.uniformVec4("color", colors::WHITE);
	spriteShader.uniformBool("useColorTexture", false);
	TEXTURES->bindTexture("digits", GL_TEXTURE0);

	std::vector<unsigned int> digits;
	if(val == 0)
		digits.push_back(0);
	while(val > 0) {
		digits.push_back(val % 10);
		val /= 10;
	}

	spriteShader.uniformVec4("color", color);
	Transform digitTransform = transform;
	for(int i = digits.size() - 1; i >= 0; i--) {
		unsigned int digit = digits.at(i);
		glm::mat4 transformMat = digitTransform.getMat();
		spriteShader.uniformMat4x4("transform", transformMat);
		selectTexture(
			"flat_sprite_shader", 
			glm::vec2(1.0f / 10.0f, 1.0f),
			glm::vec2(1.0f / 10.0f * float(digit), 0.0f)
		);
		VAOS->draw();
		digitTransform.pos.x += transform.scale.x;
	}	
}
