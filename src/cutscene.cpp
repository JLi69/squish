#include "app.hpp"
#include "gui.hpp"
#include "assets.hpp"
#include "audio.hpp"
#include "game.hpp"
#include "random_utils.hpp"
#include "colors.hpp"
#include <glad/glad.h>
#include <nuklear/nuklear_glfw_gl3.h>

static constexpr glm::vec2 getDir(float degrees) {
	float radians = glm::radians(degrees);
	return glm::vec2(cos(radians), sin(radians));
}

constexpr float ROTATION = 20.0f; // In degrees
constexpr float SPACESHIP_SPEED = 2.5f;
// Position at which the 'mafia spaceship' shoots at the spaceship
constexpr float MAFIA_SPACESHIP_SHOOT_Y = -4.0f;
// Position at which the spaceship explodes
constexpr float SPACESHIP_DESTROY_Y = 3.0f;
constexpr float SCALE = 1.0f / 20.0f;
constexpr float ESCAPE_POD_LAUNCH_TIME = 0.2f;
constexpr float INITIAL_ESCAPE_POD_SPEED = 10.0f;
constexpr float FADE_IN_TIME = 4.0f;
constexpr float BLACK_SCREEN_TIME = 1.5f;
const glm::vec2 SPACESHIP_DIR = getDir(ROTATION + 90.0f);
const glm::vec2 SPACESHIP_START = -SPACESHIP_DIR * 10.0f;
const glm::vec2 MAFIA_SPACESHIP_START = -SPACESHIP_DIR * 16.0f;

const float EXPLOSION_TIME = 
	(SPACESHIP_DESTROY_Y - SPACESHIP_START.y) / (SPACESHIP_DIR.y * SPACESHIP_SPEED);
const float SHOOT_TIME = 
	(MAFIA_SPACESHIP_SHOOT_Y - MAFIA_SPACESHIP_START.y) / (SPACESHIP_DIR.y * SPACESHIP_SPEED);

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

struct CutsceneObjects {
	std::vector<Sprite> stars;
	struct {
		Sprite sprite;
		TrailGenerator trail;
		TrailGenerator fireTrail;
		bool visible = true;
	} spaceship;
	struct {
		Sprite sprite;
		TrailGenerator trail;
		float speed = SPACESHIP_SPEED;
	} mafiaSpaceship;
	struct {
		Sprite sprite;
		Sprite innerAtmosphere;
		Sprite outerAtmosphere;
	} earth;
	struct {
		Sprite sprite;
		glm::vec2 dir;
		bool visible = false;
		float launchTimer = 0.0f;
		float speed = INITIAL_ESCAPE_POD_SPEED;
		TrailGenerator trail;
	} escapePod;
	struct {
		Sprite sprite;
		float speed;
		bool visible = false;
	} laserBullet;
	ParticleList particles;
	bool skip = false;
	float fadeInTimer = BLACK_SCREEN_TIME;
	float shootAudioTimer = 0.5f;
	int currentPart = 0;

	void generateStars();
	
	void updatePart1(float dt);
	void updatePart2(float dt);
	void update(float dt);
	
	void displayPart1(const glm::mat4 &windowCamMat);
	void displayPart2(const glm::mat4 &windowCamMat);
	void display(int w, int h, const Camera2D &camera, const Level &dummyLevel);
	
	bool part1Done() const;
	bool part2Done() const;
	bool done() const;
};

static CutsceneObjects initCutscene() {
	CutsceneObjects cutscene;

	// Generate a star field for the background
	cutscene.generateStars();

	// Spaceships
	cutscene.spaceship = {
		.sprite = Sprite("spaceship", SPACESHIP_START),
		.trail = {
			.offsets = { 
				glm::vec2(0.2f, -0.55f),
				glm::vec2(-0.2f, -0.55f),
				glm::vec2(0.55f, -0.25f),
			},
			.color = Color(0.0f, 1.0f, 1.0f, 1.0f),
			.radius = 0.1f,
			.dir = glm::vec2(0.0f, -1.0f),
			.scaleRange = { 0.4f, 0.5f },
			.speedRange = { 1.0f, 1.5f },
			.lifetimeRange = { 0.1f, 0.2f },
			.addParticleInterval = 0.05f,
		},
		.fireTrail = {
			.offsets = { 
				glm::vec2(0.5f, -0.15f),
				glm::vec2(-0.4f, -0.05f),
				glm::vec2(-0.6f, -0.25f),
				glm::vec2(0.2f, 0.0f),
				glm::vec2(0.7f, -0.05f),
			},
			.color = Color(1.0f, 0.5f, 0.0f, 0.5f),
			.radius = 0.2f,
			.dir = glm::vec2(0.0f, -1.0f),
			.scaleRange = { 0.3f, 0.4f },
			.speedRange = { 0.25f, 0.3f },
			.lifetimeRange = { 0.3f, 0.4f },
			.addParticleInterval = 0.025f,
			.z = -1.0f,
		},
	};
	cutscene.spaceship.sprite.scale = glm::vec2(36.0f, 22.0f) * SCALE;
	cutscene.spaceship.sprite.rotation = ROTATION;

	cutscene.mafiaSpaceship = {
		.sprite = Sprite("mafia_spaceship", MAFIA_SPACESHIP_START),
		.trail = {
			.offsets = { glm::vec2(0.0f, -0.4f) },
			.color = Color(1.0f, 0.5f, 0.5f, 1.0f),
			.radius = 0.2f,
			.dir = glm::vec2(0.0f, -1.0f),
			.scaleRange = { 0.5f, 0.8f },
			.speedRange = { 1.0f, 2.0f },
			.lifetimeRange = { 0.3f, 0.5f },
			.addParticleInterval = 0.075f,
		},
	};

	cutscene.mafiaSpaceship.sprite.scale = glm::vec2(50.0f, 26.0f) * SCALE;
	cutscene.mafiaSpaceship.sprite.rotation = ROTATION;

	// Earth
	cutscene.earth = {
		.sprite = Sprite("earth", glm::vec2(-8.0f, -4.0f)),
		.innerAtmosphere = Sprite("atmosphere", glm::vec2(0.0f)),
	};

	cutscene.earth.sprite.scale = glm::vec2(7.5f);
	cutscene.earth.sprite.rotation = randf_range(0.0f, 360.0f);

	cutscene.earth.innerAtmosphere.offset = cutscene.earth.sprite.offset;
	cutscene.earth.innerAtmosphere.scale = cutscene.earth.sprite.scale * 1.07f;
	cutscene.earth.innerAtmosphere.rotation = randf_range(0.0f, 360.0f);
	cutscene.earth.innerAtmosphere.multColor.a = 0.3f;

	cutscene.earth.outerAtmosphere = cutscene.earth.innerAtmosphere;
	cutscene.earth.outerAtmosphere.scale *= 1.08f;
	cutscene.earth.outerAtmosphere.rotation = randf_range(0.0f, 360.0f);
	cutscene.earth.outerAtmosphere.multColor.a = 0.5f;

	// Escape pod
	cutscene.escapePod = {
		.sprite = Sprite("escape_pod", glm::vec2(0.0f)),
		.trail = {
			.offsets = { glm::vec2(0.0f, 0.0f) },
			.color = Color(1.0f, 0.5f, 0.0f, 0.2f),
			.radius = 0.3f,
			.dir = glm::vec2(0.0f, 1.0f),
			.scaleRange = { 0.8f, 1.5f },
			.speedRange = { 3.0f, 4.0f },
			.lifetimeRange = { 0.75f, 1.2f },
			.addParticleInterval = 0.02f,
		},
	};
	cutscene.escapePod.sprite.rotation = -45.0f;
	cutscene.escapePod.sprite.scale = glm::vec2(0.3f);
	cutscene.escapePod.dir = -getDir(cutscene.escapePod.sprite.rotation + 90.0f);

	// Laser bullet
	cutscene.laserBullet.sprite = Sprite("laser_bullet", glm::vec2(0.0f));
	cutscene.laserBullet.sprite.rotation = randf_range(0.0f, 360.0f);
	cutscene.laserBullet.sprite.scale = glm::vec2(0.3f);
	float dist = glm::length(SPACESHIP_START - MAFIA_SPACESHIP_START);
	cutscene.laserBullet.speed = dist / (EXPLOSION_TIME - SHOOT_TIME);

	return cutscene;
}

void CutsceneObjects::generateStars() {
	stars.clear();
	// Generate a star field for the background
	for(int i = 0; i < 160; i++) {
		Sprite star = Sprite("star", glm::vec2(0.0f));	
		star.scale = glm::vec2(randf_range(0.05f, 0.25f));
		star.rotation = randf_range(0.0f, 360.0f);
		const float RANGE = 10.0f;
		star.offset = glm::vec2(randf_range(-RANGE, RANGE), randf_range(-RANGE, RANGE));
		star.multColor *= randf_range(0.7f, 1.0f);
		star.multColor.a = 1.0f;
		stars.push_back(star);
	}
}

void CutsceneObjects::updatePart1(float dt) {	
	earth.sprite.rotation += dt * 10.0f;
	earth.innerAtmosphere.rotation -= dt * 10.0f;
	earth.outerAtmosphere.rotation += dt * 4.0f;

	if(fadeInTimer > 0.0f) {
		if(shootAudioTimer <= 0.0f) {
			if(rand() % 3 == 0)
				SNDSRC->playid("explosion", glm::vec3(0.0f), 0.25f);
			else
				SNDSRC->playid("laser");
			shootAudioTimer = randf_range(0.5f, 1.2f);
		}
		shootAudioTimer -= dt;
		fadeInTimer -= dt;
		if(fadeInTimer <= 0.0f)
			SNDSRC->playid("explosion", glm::vec3(0.0f), 0.25f);
		return;
	}

	float prevy = spaceship.sprite.offset.y;
	spaceship.sprite.offset += SPACESHIP_DIR * dt * SPACESHIP_SPEED;
	if(prevy < SPACESHIP_DESTROY_Y && spaceship.sprite.offset.y >= SPACESHIP_DESTROY_Y) {
		SNDSRC->playid("explosion");
		addExplosion(particles, 32, spaceship.sprite.offset, colors::SLIME_GREEN);
		spaceship.visible = false;
		laserBullet.visible = false;
		escapePod.visible = true;
		escapePod.sprite.offset = spaceship.sprite.offset;
	}
    
	prevy = mafiaSpaceship.sprite.offset.y;
	mafiaSpaceship.sprite.offset += SPACESHIP_DIR * dt * mafiaSpaceship.speed;
	if(!spaceship.visible)
		mafiaSpaceship.speed += 3.0f * dt;
	if(prevy < MAFIA_SPACESHIP_SHOOT_Y && 
		mafiaSpaceship.sprite.offset.y >= MAFIA_SPACESHIP_SHOOT_Y) {
		SNDSRC->playid("laser");
		laserBullet.visible = true;
		laserBullet.sprite.offset = mafiaSpaceship.sprite.offset + SPACESHIP_DIR * 0.5f;
	}                                          	
                                               	
	laserBullet.sprite.rotation += dt * 720.0f;       	
	laserBullet.sprite.offset += SPACESHIP_DIR * laserBullet.speed * dt;
                                               	
	// Update escape pod
	if(escapePod.visible)
		escapePod.launchTimer += dt;
	if(escapePod.launchTimer > ESCAPE_POD_LAUNCH_TIME) {
		escapePod.sprite.offset += escapePod.dir * escapePod.speed * dt;	

		escapePod.speed = fmax(escapePod.speed - escapePod.speed * dt, 0.0f);
		escapePod.sprite.scale.x = fmax(escapePod.sprite.scale.x - dt * 0.1f, 0.0f);
		escapePod.sprite.scale.y = escapePod.sprite.scale.x;
	}

	// Add a trail to the spaceships
	if(spaceship.visible) {
		spaceship.trail.addTrail(particles, spaceship.sprite.offset, ROTATION, 4, dt);
		spaceship.fireTrail.addTrail(particles, spaceship.sprite.offset, ROTATION, 4, dt);
	}
	mafiaSpaceship.trail.addTrail(particles, mafiaSpaceship.sprite.offset, ROTATION, 4, dt);	
}

void CutsceneObjects::updatePart2(float dt) {
	escapePod.sprite.offset += escapePod.speed * escapePod.dir * dt;
	escapePod.trail.addTrail(particles, escapePod.sprite.offset, escapePod.sprite.rotation, 8, dt);
}

void CutsceneObjects::update(float dt) {
	// Skip cutscene
	if(getKeyInputState(GLFW_KEY_Z) == JUST_PRESSED 
		|| getKeyInputState(GLFW_KEY_ENTER) == JUST_PRESSED)
		skip = true;

	switch(currentPart) {
	case 1:
		updatePart1(dt);
		if(part1Done()) {
			generateStars();
			currentPart++;
			escapePod.sprite.scale = glm::vec2(1.0f);
			escapePod.sprite.offset = glm::vec2(8.0f, 8.0f);
			escapePod.speed = INITIAL_ESCAPE_POD_SPEED * 0.75f;
		}
		break;
	case 2:
		updatePart2(dt);
		if(part2Done()) {
			currentPart++;
			SNDSRC->playid("explosion");
			fadeInTimer = 5.0f;
		}
		break;
	case 0: // Fall through
	case 3:
		fadeInTimer -= dt;
		if(fadeInTimer <= 0.0f) {
			fadeInTimer = FADE_IN_TIME;
			currentPart++;
		}
		break;
	default:
		break;
	}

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
}

void CutsceneObjects::displayPart1(const glm::mat4 &windowCamMat) {
	for(const auto &star : stars)
		displaySprite2D(star, glm::vec2(0.0f), windowCamMat, 1.0f);

	displaySprite2D(earth.outerAtmosphere, glm::vec2(0.0f), windowCamMat);
	displaySprite2D(earth.sprite, glm::vec2(0.0f), windowCamMat);
	displaySprite2D(earth.innerAtmosphere, glm::vec2(0.0f), windowCamMat);
	
	if(spaceship.visible)
		displaySprite2D(spaceship.sprite, glm::vec2(0.0f), windowCamMat);
	if(escapePod.visible)
		displaySprite2D(escapePod.sprite, glm::vec2(0.0f), windowCamMat);
	if(laserBullet.visible)
		displaySprite2D(laserBullet.sprite, glm::vec2(0.0f), windowCamMat);
	
	displaySprite2D(mafiaSpaceship.sprite, glm::vec2(0.0f), windowCamMat);
}

void CutsceneObjects::displayPart2(const glm::mat4 &windowCamMat) {
	for(const auto &star : stars)
		displaySprite2D(star, glm::vec2(0.0f), windowCamMat, 1.0f);

	displaySprite2D(escapePod.sprite, glm::vec2(0.0f), windowCamMat);
}

void CutsceneObjects::display(int w, int h, const Camera2D &camera, const Level &dummyLevel) {
	if(currentPart == 0)
		return;
	
	glm::mat4 camMat = camera.getMat();
	glm::mat4 windowMat = calculateWindowMat(w, h, DEFAULT_ZOOM);
	glm::mat4 windowCamMat = windowMat * camMat;

	setupShaderCam("flat_sprite_shader", w, h, DEFAULT_ZOOM, camMat);
	
	switch(currentPart) {
	case 1:
		displayPart1(windowCamMat);
		break;
	case 2:
		displayPart2(windowCamMat);
		break;
	default:
		break;
	}
	
	// Display particles
	selectTexture("flat_sprite_shader", glm::vec2(1.0f), glm::vec2(1.0f));
	unsigned int particleCount = 0;
	for(const auto &particle : particles) {
		if(particle == nullptr)
			continue;
		if(displayParticle(*particle, dummyLevel, windowCamMat))
			particleCount++;
	}
}

bool CutsceneObjects::part1Done() const {
	if(escapePod.sprite.scale.x > 0.0f)
		return false;
	if(mafiaSpaceship.sprite.offset.y <= 36.0f)
		return false;
	return true;
}

bool CutsceneObjects::part2Done() const {
	if(escapePod.sprite.offset.y > -24.0f)
		return false;
	return true;
}

bool CutsceneObjects::done() const {
	if(skip)
		return true;
	if(currentPart <= 3)
		return false;
	if(SNDSRC->sourceCount() > 0)
		return false;
	return true;
}

static void displaySkipText(nk_context *ctx, nk_glfw *glfw, int w, int h) {
	nk_style* s = &ctx->style;
	nk_style_push_style_item(ctx, &s->window.fixed_background, gui::TRANSPARENT);
	const float PADDING = 16.0f * gui::getUiZoomValue(w, h);
	float width = w - 2.0f * PADDING, height = h - 2.0f * PADDING;
	if(nk_begin(ctx, "skip_cutscene", nk_rect(PADDING, PADDING, width, height), NK_WINDOW_NO_SCROLLBAR)) {
		gui::UiZoom zoom = gui::getUiZoom(w, h);
		ctx->style.text.color = nk_rgb(255, 255, 255);
		gui::setRegularFont(ctx, zoom);
		nk_layout_row_static(ctx, height, width, 1);
		nk_label(ctx, gui::getText("skip").c_str(), NK_TEXT_ALIGN_BOTTOM | NK_TEXT_ALIGN_RIGHT);
		FONTS->popFont(ctx);
	}
	nk_end(ctx);
	nk_style_pop_style_item(ctx);	
}

static void displayIntroTitle(nk_context *ctx, nk_glfw *glfw, int w, int h, float fadeIn) {
	if(fadeIn <= 0.0f)
		return;

	nk_style* s = &ctx->style;
	
	float normalizedTime = fadeIn / FADE_IN_TIME;
	float backgroundTime = powf(fmin(normalizedTime * 1.5f, 1.0f), 2.0f);
	int backgroundAlpha = int(255.0f * fmin(backgroundTime, 1.0f));
	float textTime = powf(fmin(normalizedTime * 4.0f, 1.0f), 2.0f);
	int textAlpha = int(255.0f * fmin(textTime, 1.0f));

	nk_style_item background = nk_style_item_color(nk_rgba(0, 0, 0, backgroundAlpha));
	nk_style_push_style_item(ctx, &s->window.fixed_background, background);
	const float PADDING = 16.0f * gui::getUiZoomValue(w, h);
	if(nk_begin(ctx, "cutscene_title", nk_rect(0, 0, w, h), NK_WINDOW_NO_SCROLLBAR)) {
		gui::UiZoom zoom = gui::getUiZoom(w, h);
		ctx->style.text.color = nk_rgba(255, 255, 255, textAlpha);
		gui::setRegularFont(ctx, zoom);
		nk_layout_row_static(ctx, h, w, 1);
		nk_label(ctx, gui::getText("cutscene_title").c_str(), NK_TEXT_CENTERED);
		FONTS->popFont(ctx);
	}
	nk_end(ctx);
	nk_style_pop_style_item(ctx);
}

// Code to make an intro cut scene for the game
void cutscene(GLFWwindow *window, nk_context *ctx, nk_glfw *glfw) {	
	CutsceneObjects cutscene = initCutscene();
	Camera2D camera;
	// Dummy level for rendering particles, does nothing else
	const Level dummyLevel = Level(-16, -16, 16, 16);

	float dt = 0.0f;
	while(!glfwWindowShouldClose(window) && !cutscene.done()) {
		float begin = glfwGetTime();	

		cutscene.update(dt);

		int w, h;
		glfwGetWindowSize(window, &w, &h);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		cutscene.display(w, h, camera, dummyLevel);	
		nk_glfw3_new_frame(glfw);
		if(cutscene.currentPart == 1)
			displayIntroTitle(ctx, glfw, w, h, cutscene.fadeInTimer);
		displaySkipText(ctx, glfw, w, h);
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
