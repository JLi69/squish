#include "dropped_item.hpp"
#include "enemies/enemies.hpp"
#include "random_utils.hpp"

DroppedItem::DroppedItem(const std::string &itemId, int px, int py) {
	x = px;
	y = py;
	
	std::string textureId = itemId;
	const float SCALE = 0.7f;
	glm::vec2 offset = enemies::DEFAULT_ENEMY_OFFSET * SCALE / enemies::DEFAULT_ENEMY_SCALE;
	defaultOffsetY = offset.y;
	
	sprite = Sprite(textureId, offset);
	sprite.scale = glm::vec2(SCALE);
	sprite.shadowScale = glm::vec2(1.0f, 0.4f);
	sprite.shadowOffset = glm::vec2(0.0f, -0.135f);
	
	id = itemId;
	
	offsetY = AnimationValue(0.0f, 0.1f, 1.0f);
	offsetY.loop = true;
	offsetY.time = randf();
	if(rand() % 2 == 0)
		offsetY.direction *= -1.0f;
}

std::string DroppedItem::getId() const {
	return id;
}

void DroppedItem::update(float dt) {
	Actor::update(dt);

	offsetY.update(dt);
	sprite.offset.y = defaultOffsetY + offsetY.value();
}
