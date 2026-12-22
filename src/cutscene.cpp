#include "app.hpp"
#include "gui.hpp"
#include "assets.hpp"
#include "audio.hpp"
#include "game.hpp"
#include "random_utils.hpp"
#include "colors.hpp"
#include <glad/glad.h>
#include <nuklear/nuklear_glfw_gl3.h>

// Remove nullptr instances from a vector of unique_ptrs, stop when maxRemove
// items are removed. However, if maxRemove is negative, remove all nullptr
// instances.
template<typename T>
static unsigned int cleanupList(std::vector<std::unique_ptr<T>> &list, unsigned int maxRemove = 32) {
	unsigned int removed = 0;
	while(removed < maxRemove || maxRemove < 0) {
		int index = -1;
		for(int i = 0; i < list.size(); i++) {
			if(list.at(i) == nullptr) {
				index = i;
				break;
			}
		}
		if(index < 0)
			break;
		list.at(index) = std::move(list.at(list.size() - 1));
		list.pop_back();
		removed++;
	}
	return removed;
}

// Code to make an intro cut scene for the game
// This code is awful but it does the job.
void cutscene(GLFWwindow *window, nk_context *ctx, nk_glfw *glfw) {
	const float ROTATION = 20.0f; // In degrees
	const glm::vec2 DIR = glm::vec2(
		cos(glm::radians(ROTATION + 90.0f)),
		sin(glm::radians(ROTATION + 90.0f))
	);
	const float SPACESHIP_SPEED = 3.0f;
	const float SPACESHIP_SHOOT_Y = -4.0f;
	const float SPACESHIP_DESTROY_Y = 3.0f;
	const float SCALE = 1.0f / 20.0f;

	std::vector<Sprite> stars;
	// Generate a star field for the background
	for(int i = 0; i < 160; i++) {
		Sprite star = Sprite("star", glm::vec2(0.0f));
		star.scale = glm::vec2(randf_range(0.05f, 0.25f));
		star.rotation = randf_range(0.0f, 360.0f);
		const float RANGE = 10.0f;
		star.offset = glm::vec2(randf_range(-RANGE, RANGE), randf_range(-RANGE, RANGE));
		star.multColor *= randf_range(0.7f, 0.9f);
		star.multColor.a = 1.0f;
		stars.push_back(star);
	}

	Sprite spaceship = Sprite("spaceship", -DIR * 10.0f);
	spaceship.scale = glm::vec2(36.0f, 22.0f) * SCALE;
	spaceship.rotation = ROTATION;
	TrailGenerator spaceshipTrail = {
		.offsets = { 
			glm::vec2(0.2f, -0.55f),
			glm::vec2(-0.2f, -0.55f),
			glm::vec2(0.55f, -0.25f),
			glm::vec2(-0.55f, -0.25f),
		},
		.color = Color(0.0f, 1.0f, 1.0f, 1.0f),
		.radius = 0.1f,
		.dir = glm::vec2(0.0f, -1.0f),
		.scaleRange = { 0.4f, 0.5f },
		.speedRange = { 1.0f, 1.5f },
		.lifetimeRange = { 0.1f, 0.2f },
		.addParticleInterval = 0.05f,
	};

	Sprite mafiaSpaceship = Sprite("mafia_spaceship", -DIR * 16.0f);
	mafiaSpaceship.scale = glm::vec2(50.0f, 26.0f) * SCALE;
	mafiaSpaceship.rotation = ROTATION;
	TrailGenerator mafiaTrail = {
		.offsets = { glm::vec2(0.0f, -0.4f) },
		.color = Color(1.0f, 0.5f, 0.5f, 1.0f),
		.radius = 0.2f,
		.dir = glm::vec2(0.0f, -1.0f),
		.scaleRange = { 0.5f, 0.8f },
		.speedRange = { 1.0f, 2.0f },
		.lifetimeRange = { 0.3f, 0.5f },
		.addParticleInterval = 0.075f,
	};

	Sprite earth = Sprite("earth", glm::vec2(-8.0f, -4.0f));
	earth.scale *= 7.5f;
	earth.rotation = randf_range(0.0f, 360.0f);

	Sprite atmosphere = Sprite("atmosphere", earth.offset);
	atmosphere.scale = earth.scale * 1.07f;
	atmosphere.rotation = randf_range(0.0f, 360.0f);
	atmosphere.multColor.a = 0.3f;

	Sprite outerAtmosphere = atmosphere;
	outerAtmosphere.scale *= 1.08f;
	outerAtmosphere.rotation = randf_range(0.0f, 360.0f);
	outerAtmosphere.multColor.a = 0.5f;

	Sprite laserBullet = Sprite("laser_bullet", glm::vec2(0.0f));
	laserBullet.rotation = randf_range(0.0f, 360.0f);
	laserBullet.scale = glm::vec2(0.3f);
	float explosionTime = (SPACESHIP_DESTROY_Y - spaceship.offset.y) / (DIR.y * SPACESHIP_SPEED);
	float shootTime = (SPACESHIP_SHOOT_Y - mafiaSpaceship.offset.y) / (DIR.y * SPACESHIP_SPEED);
	float dist = glm::length(spaceship.offset - mafiaSpaceship.offset);
	float bulletSpeed = dist / (explosionTime - shootTime);

	Sprite escapePod = Sprite("escape_pod", glm::vec2(0.0f));
	escapePod.rotation = -45.0f;
	escapePod.scale = glm::vec2(0.3f);
	glm::vec2 escapePodDir = -glm::vec2(
		cos(glm::radians(escapePod.rotation + 90.0f)), 
		sin(glm::radians(escapePod.rotation + 90.0f))
	);

	ParticleList particles;
	Camera2D camera;
	const Level level = Level(-64, -64, 64, 64);

	float dt = 0.0f;
	while(!glfwWindowShouldClose(window)) {
		float begin = glfwGetTime();

		// Skip cutscene
		if(getKeyInputState(GLFW_KEY_Z) == JUST_PRESSED 
			|| getKeyInputState(GLFW_KEY_ENTER) == JUST_PRESSED)
			break;

		float prevy = spaceship.offset.y;
		spaceship.offset += DIR * dt * SPACESHIP_SPEED;
		if(prevy < SPACESHIP_DESTROY_Y && spaceship.offset.y >= SPACESHIP_DESTROY_Y) {
			SNDSRC->playid("explosion");
			addExplosion(particles, 32, spaceship.offset, colors::SLIME_GREEN);
			escapePod.offset = spaceship.offset;
		}

		prevy = mafiaSpaceship.offset.y;
		mafiaSpaceship.offset += DIR * dt * SPACESHIP_SPEED;
		if(prevy < SPACESHIP_SHOOT_Y && mafiaSpaceship.offset.y >= SPACESHIP_SHOOT_Y) {
			SNDSRC->playid("laser");
			laserBullet.offset = mafiaSpaceship.offset + DIR * 0.5f;
		}

		laserBullet.rotation += dt * 720.0f;
		laserBullet.offset += DIR * bulletSpeed * dt;

		// Update escape pod
		if(spaceship.offset.y >= SPACESHIP_DESTROY_Y + 1.5f) {
			escapePod.offset += escapePodDir * 8.0f * dt;
			if(escapePod.offset.y < 0.0f) {
				escapePod.scale.x = fmax(escapePod.scale.x - dt * 0.5f, 0.0f);
				escapePod.scale.y = escapePod.scale.x;
			}
		}

		if(escapePod.scale.x <= 0.0f && mafiaSpaceship.offset.y > 13.0f)
			break;
		
		earth.rotation += dt * 10.0f;
		atmosphere.rotation -= dt * 10.0f;
		outerAtmosphere.rotation += dt * 4.0f;

		// Add a trail to the spaceships
		if(spaceship.offset.y < SPACESHIP_DESTROY_Y)
			spaceshipTrail.addTrail(particles, spaceship.offset, ROTATION, 4, dt);
		mafiaTrail.addTrail(particles, mafiaSpaceship.offset, ROTATION, 4, dt);

		// Update particle list
		cleanupList(particles);
		for(auto &particle : particles) {
			if(particle == nullptr)
				continue;
			if(particle->finished()) {
				particle.reset();
				continue;
			}
			particle->update(dt);
		}

		int w, h;
		glfwGetWindowSize(window, &w, &h);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		glm::mat4 camMat = camera.getMat();
		glm::mat4 windowMat = calculateWindowMat(w, h, DEFAULT_ZOOM);
		glm::mat4 windowCamMat = windowMat * camMat;

		setupShaderCam("flat_sprite_shader", w, h, DEFAULT_ZOOM, camMat);
		for(const auto &star : stars)
			displaySprite2D(star, glm::vec2(0.0f), windowCamMat);
		displaySprite2D(outerAtmosphere, glm::vec2(0.0f), windowCamMat);
		displaySprite2D(earth, glm::vec2(0.0f), windowCamMat);
		displaySprite2D(atmosphere, glm::vec2(0.0f), windowCamMat);
		if(spaceship.offset.y < SPACESHIP_DESTROY_Y)
			displaySprite2D(spaceship, glm::vec2(0.0f), windowCamMat);
		else
			displaySprite2D(escapePod, glm::vec2(0.0f), windowCamMat);
		if(mafiaSpaceship.offset.y > SPACESHIP_SHOOT_Y && spaceship.offset.y < SPACESHIP_DESTROY_Y)
			displaySprite2D(laserBullet, glm::vec2(0.0f), windowCamMat);
		displaySprite2D(mafiaSpaceship, glm::vec2(0.0f), windowCamMat);
		// Display particles
		selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(1.0f));
		unsigned int particleCount = 0;
		for(const auto &particle : particles) {
			if(particle == nullptr)
				continue;
			if(displayParticle(*particle, level, windowCamMat))
				particleCount++;
		}

		nk_glfw3_new_frame(glfw);
		nk_style* s = &ctx->style;
		nk_style_push_style_item(ctx, &s->window.fixed_background, gui::TRANSPARENT);
		const float PADDING = 16.0f * gui::getUiZoomValue(w, h);
		if(nk_begin(ctx, "skip_cutscene", nk_rect(PADDING, PADDING, w - 2.0f * PADDING, h - 2.0f * PADDING), NK_WINDOW_NO_SCROLLBAR)) {
			gui::UiZoom zoom = gui::getUiZoom(w, h);
			ctx->style.text.color = nk_rgb(255, 255, 255);
			gui::setRegularFont(ctx, zoom);
			nk_layout_row_static(ctx, (float(h) - 2.0f * PADDING) / 2.0f - PADDING, float(w) - 2.0f * PADDING, 1);
			nk_label(ctx, gui::getText("cutscene_title").c_str(), NK_TEXT_ALIGN_TOP | NK_TEXT_ALIGN_LEFT);
			nk_layout_row_static(ctx, (float(h) - 2.0f * PADDING) / 2.0f, float(w) - 2.0f * PADDING, 1);
			nk_label(ctx, gui::getText("skip").c_str(), NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_RIGHT);
			FONTS->popFont(ctx);
		}
		nk_end(ctx);
		nk_style_pop_style_item(ctx);
		nk_glfw3_render(glfw, NK_ANTI_ALIASING_ON, MAX_ELEMENT_BUFFER, MAX_VERTEX_BUFFER);
		glEnable(GL_DEPTH_TEST);
		glEnable(GL_BLEND);

		SNDSRC->cleanupSources();

		updateInputStates();
		glfwSwapBuffers(window);
		glfwPollEvents();

		dt = glfwGetTime() - begin;
	}

	SNDSRC->stopAll();
}
