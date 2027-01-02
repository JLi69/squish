#pragma once

#include "actor.hpp"
#include <vector>
#include <memory>

class DroppedItem : public Actor {
	AnimationValue offsetY;
	float defaultOffsetY = 0.0f;
	std::string id;
public:
	DroppedItem(const std::string &itemId, int px, int py);
	std::string getId() const;
	void update(float dt) override;
};

typedef std::vector<std::unique_ptr<DroppedItem>> ItemList;
