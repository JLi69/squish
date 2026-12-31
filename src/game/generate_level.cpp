#include "generate_level.hpp"

Room::Room(int posX, int posY, int halfWidth, int halfHeight) {
	x = posX;
	y = posY;
	halfw = halfWidth;
	halfh = halfHeight;
}

bool Room::contains(int px, int py) const {
	return px >= x - halfw && px <= x + halfw && py >= y - halfh && py <= y + halfh;
}

bool Room::intersects(const Room &other) const {
	return x + halfw + 2 >= other.x - other.halfw - 2 &&
			x - halfw - 2 <= other.x + other.halfw + 2 &&
			y + halfh + 2 >= other.y - other.halfh - 2 &&
			y - halfh - 2 <= other.y + other.halfh + 2;
}

GeneratedLevel genTestLevel() {
	GeneratedLevel genLevel;

	Level testLevel(-8, -8, 8, 8);

	// Generate walls and floors
	for(int x = -4; x <= 4; x++) {
		for(int y = -4; y <= 4; y++) {
			testLevel.setFloorTile(x, y, "stone_floor");
			if((x >= -2 && x <= 0) && y == 2) {
				testLevel.setWallTile(x, y, "brick");
				continue;
			}
			if(abs(x) == 4 || abs(y) == 4) {
				testLevel.setWallTile(x, y, "brick");
				continue;
			}
		}
	}
	testLevel.setWallTile(2, -2, "brick");

	// Add a pushable crate
	testLevel.setWallTile(-2, -2, "crate");
	testLevel.setWallTile(-1, 0, "crate");

	testLevel.setWallTile(2, 0, "free_item");
	testLevel.setWallTile(2, 2, "item");

	testLevel.setFloorTile(3, 3, "inactive_teleporter");

	genLevel.spawnEnemy(std::make_unique<SkeletonWarrior>(-3, 0));
	genLevel.level = testLevel;
	genLevel.waveWeights = {
		{ 1, [](int x, int y) { return std::make_unique<Slime>(x, y); } },
	};

	return genLevel;
}

GeneratedLevel genLobbyLevel(std::mt19937 &levelGenRand) {
	GeneratedLevel genLevel;

	constexpr int SZ = 32;
	constexpr int CRATER_RADIUS = 8;
	Level level(-SZ, -SZ, SZ, SZ);

	// Create the crash crater
	for(int x = -SZ; x <= SZ; x++) {
		for(int y = -SZ; y <= SZ; y++) {
			level.setFloorTile(x, y, "dirt");
			if(std::abs(x) == SZ || std::abs(y) == SZ) {
				level.setWallTile(x, y, "stone");
				continue;
			}

			float dist = sqrtf(float(x * x + y * y));
			float prob = (dist - 6.0f) / (CRATER_RADIUS - 6.0f);
			float randVal = float(levelGenRand() % 100) / 100.0f;
			if(randVal > prob)
				continue;

			level.setWallTile(x, y, "dirt");
		}
	}

	// Build the escape pod
	for(int x = -2; x <= 2; x++) {
		for(int y = -2; y <= 2; y++) {
			if(y == 2 && std::abs(x) < 2)
				level.setWallTile(x, y, "escape_pod_wall");
			else if(std::abs(x) == 2 && std::abs(y) < 2)
				level.setWallTile(x, y, "escape_pod_wall_side");
			level.setFloorTile(x, y, "escape_pod_floor");
		}
	}
	level.setWallTile(-2, 2, "escape_pod_corner_top_left");
	level.setWallTile(2, 2, "escape_pod_corner_top_right");
	level.setWallTile(-2, -2, "escape_pod_corner_bottom_left");
	level.setWallTile(2, -2, "escape_pod_corner_bottom_right");
	level.setWallTile(-1, -2, "escape_pod_front_left");
	level.setWallTile(1, -2, "escape_pod_front_right");
	level.setFloorTile(0, -2, "escape_pod_door");
	level.setWallTile(0, 1, "computer");
	level.setWallTile(0, -2, Tile());

	// Some random crates
	level.setWallTile(-4, 2, "crate");
	level.setWallTile(5, -1, "crate");
	level.setWallTile(1, 5, "crate");

	// Dig tunnel
	for(int y = 0; y >= -14; y--) {
		level.setWallTile(0, y, Tile());
		if(level.getWallTile(1, y).tileId == tile("dirt").tileId)
			level.setWallTile(1, y, Tile());
		if(level.getWallTile(-1, y).tileId == tile("dirt").tileId)
			level.setWallTile(-1, y, Tile());
	}

	// Teleporter room
	constexpr int RADIUS = 5;
	constexpr int CENTER_X = 0;
	constexpr int CENTER_Y = -12;
	for(int dx = -RADIUS; dx <= RADIUS; dx++) {
		for(int dy = -RADIUS; dy <= RADIUS; dy++) {
			float dist = sqrtf(float(dx * dx + dy * dy));
			if(dist >= RADIUS)
				continue;
			int x = CENTER_X + dx, y = CENTER_Y + dy;
			if(dist >= float(RADIUS) - 1.5f)
				level.setWallTile(x, y, "brick");
			else
				level.setWallTile(x, y, Tile());
			level.setFloorTile(x, y, "stone_floor");
		}
	}
	level.setWallTile(CENTER_X, CENTER_Y + RADIUS - 1, Tile());
	level.setFloorTile(CENTER_X, CENTER_Y, "teleporter");

	level.setWallTile(-1, -7, "purple_energy_block");
	level.setWallTile(-2, -7, "dirt");
	level.setWallTile(-1, -6, "dirt");
	level.setWallTile(-2, -6, "dirt");
	level.setWallTile(CENTER_X + 1, CENTER_Y + 1, "purple_energy_block");
	level.setWallTile(CENTER_X - 1, CENTER_Y - 1, "purple_energy_block");
	level.setWallTile(CENTER_X + 1, CENTER_Y - 1, "purple_energy_block");

	level.lobby = true;
	genLevel.level = level;
	return genLevel;
}

void createRoom(Level &level, Room room, const std::string &wallTile) {
	int left = room.x - room.halfw - 1,
		right = room.x + room.halfw + 1,
		top = room.y + room.halfh + 1,
		bottom = room.y - room.halfh - 1;
	for(int x = left; x <= right; x++) {
		for(int y = bottom; y <= top; y++) {
			if(x == left || x == right || y == bottom || y == top) {
				if(level.getWallTile(x, y).isEmpty())
					continue;
				level.setWallTile(x, y, wallTile);
				continue;
			}
			level.setWallTile(x, y, "empty");
		}
	}
}

void GeneratedLevel::spawnEnemy(std::unique_ptr<Enemy> enemy) {
	enemies.push_back(std::move(enemy));
}
