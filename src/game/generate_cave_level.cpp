#include "generate_level.hpp"
#include <stack>

constexpr int CAVE_SIZE = 80;
constexpr int ROOM_DIST = 5;
constexpr int MARGIN = 16;

const EnemySpawnWeights CAVE_ENEMIES = {
	{ 8, [](int x, int y) { return std::make_unique<Slime>(x, y); } },
	{ 6, [](int x, int y) { return std::make_unique<Snake>(x, y); } },
	{ 5, [](int x, int y) { return std::make_unique<Bug>(x, y); } },
	{ 3, [](int x, int y) { return std::make_unique<Eyeball>(x, y); } },
	{ 3, [](int x, int y) { return std::make_unique<SkeletonWarrior>(x, y); } },
	{ 3, [](int x, int y) { return std::make_unique<BlueSlime>(x, y); } },
};

const EnemySpawnWeights CAVE_WAVE_WEIGHTS = {
	{ 4, [](int x, int y) { return std::make_unique<Slime>(x, y); } },
	{ 3, [](int x, int y) { return std::make_unique<Snake>(x, y); } },
	{ 4, [](int x, int y) { return std::make_unique<Bug>(x, y); } },
	{ 3, [](int x, int y) { return std::make_unique<Eyeball>(x, y); } },
	{ 2, [](int x, int y) { return std::make_unique<SkeletonWarrior>(x, y); } },
	{ 4, [](int x, int y) { return std::make_unique<BlueSlime>(x, y); } },
};

static void createDungeonRoom(
	Level &level,
	Room room,
	const std::string &wallTile, 
	const std::string &floorTile
) {
	int left = room.x - room.halfw - 1,
		right = room.x + room.halfw + 1,
		top = room.y + room.halfh + 1,
		bottom = room.y - room.halfh - 1;
	const int doorX[] = { left, right, room.x, room.x };
	const int doorY[] = { room.y, room.y, bottom, top };
	for(int x = left; x <= right; x++) {
		for(int y = bottom; y <= top; y++) {
			if(x == left || x == right || y == bottom || y == top) {
				level.setWallTile(x, y, wallTile);	
				continue;
			}
			level.setWallTile(x, y, "empty");
			level.setFloorTile(x, y, floorTile);
		}
	}

	for(int i = 0; i < 4; i++) {
		level.setFloorTile(doorX[i], doorY[i], floorTile);
		for(int dx = -1; dx <= 1; dx++) {
			for(int dy = -1; dy <= 1; dy++) {
				if(level.getWallTile(doorX[i] + dx, doorY[i] + dy).tileId == tile("brick").tileId)
					continue;
				level.setWallTile(doorX[i] + dx, doorY[i] + dy, "empty");
			}
		}
		level.setWallTile(doorX[i], doorY[i], "empty");
	}
}

static bool addNewRooms(
	int x, int y, int halfw, int halfh,
	std::stack<Room> &rooms, 
	const std::set<std::pair<int, int>> &visited,
	int index
) {
	const int diffX[] = { ROOM_DIST, -ROOM_DIST, 0, 0 };
	const int diffY[] = { 0, 0, ROOM_DIST, -ROOM_DIST };

	// Attempt to find an open room space
	for(int i = 0; i < 4; i++) {
		int dx = diffX[(index + i) % 4],
			dy = diffY[(index + i) % 4];
		if(x + dx < -CAVE_SIZE + MARGIN + halfw || x + dx > CAVE_SIZE - MARGIN - halfw)
			continue;
		if(y + dy < -CAVE_SIZE + MARGIN + halfh || y + dy > CAVE_SIZE - MARGIN - halfh)
			continue;
		if(visited.count({ x + dx, y + dy }))
			continue;
		int adjCount = 0;
		for(int j = 0; j < 4; j++)
			adjCount += visited.count({ x + dx + diffX[j], y + dy + diffY[j] });
		if(adjCount >= 2)
			continue;
		rooms.push(Room(x + dx, y + dy, halfw, halfh));
		return true;
	}

	return false;
}

static void spawnEnemy(GeneratedLevel &genLevel, int x, int y, unsigned int randval) {
	auto enemySpawner = getRandEnemy(CAVE_ENEMIES, randval);
	std::unique_ptr<Enemy> enemy = enemySpawner(x, y);
	if(enemy)
		genLevel.spawnEnemy(std::move(enemy));
}

static void createExitRoom(Level &level, Room exitRoom) {
	createDungeonRoom(level, exitRoom, "brick", "stone_floor");
	level.setFloorTile(exitRoom.x, exitRoom.y, "inactive_teleporter");
	level.setWallTile(exitRoom.x - 2, exitRoom.y - 2, "purple_energy_block");
	level.setWallTile(exitRoom.x + 2, exitRoom.y - 2, "purple_energy_block");
	level.setWallTile(exitRoom.x - 2, exitRoom.y + 2, "purple_energy_block");
	level.setWallTile(exitRoom.x + 2, exitRoom.y + 2, "purple_energy_block");
}

static bool isAdjacentTo(Level &level, int x, int y, uint16_t tileId) {
	for(int dx = -1; dx <= 1; dx++)
		for(int dy = -1; dy <= 1; dy++)
			if(level.getWallTile(x + dx, y + dy).tileId == tileId)
				return true;

	return false;
}

GeneratedLevel genCaveLevel(std::mt19937 &levelGenRand) {
	GeneratedLevel genLevel;
	genLevel.level = Level(-CAVE_SIZE, -CAVE_SIZE, CAVE_SIZE, CAVE_SIZE);
	Level &level = genLevel.level;

	for(int x = -CAVE_SIZE; x <= CAVE_SIZE; x++) {
		for(int y = -CAVE_SIZE; y <= CAVE_SIZE; y++) {
			level.setFloorTile(x, y, "dirt");
			level.setWallTile(x, y, "stone");
		}
	}

	std::set<std::pair<int, int>> visited;
	std::stack<Room> rooms;
	std::vector<Room> emptyRooms;
	rooms.push(Room(0, 0, 3, 3));
	emptyRooms.push_back(rooms.top());

	// Create the rooms
	bool placedExitRoom = false;
	Room exitRoom = Room(0, 0, 3, 3);
	while(!rooms.empty()) {
		Room room = rooms.top();
		int halfw = levelGenRand() % 4 + 3,
			halfh = levelGenRand() % 4 + 3;
		if(visited.count({ room.x, room.y })) {	
			if(!addNewRooms(room.x, room.y, halfw, halfh, rooms, visited, levelGenRand() % 4))
				rooms.pop();
			continue;
		}
		createRoom(level, room, "dirt");
		visited.insert({ room.x, room.y });
		if((rooms.size() > 2 && levelGenRand() % 3 == 0) || rooms.size() >= 3) {
			if(levelGenRand() % 8 == 0)
				emptyRooms.push_back(room);
			rooms.pop();
		}
		if(!addNewRooms(room.x, room.y, halfw, halfh, rooms, visited, levelGenRand() % 4)) {
			// Place exit room
			if(!placedExitRoom) {
				room.halfh = 3;
				room.halfw = 3;
				room.exitRoom = true;
				exitRoom = room;
				placedExitRoom = true;
			}
			else if(levelGenRand() % 8 == 0)
				emptyRooms.push_back(room);
			rooms.pop();
		}
	}

	for(int x = -CAVE_SIZE; x <= CAVE_SIZE; x++) {
		for(int y = -CAVE_SIZE; y <= CAVE_SIZE; y++) {
			bool canPlaceTile = true;
			for(const auto &room : emptyRooms)
				if(room.contains(x, y))
					canPlaceTile = false;
			if(!canPlaceTile)
				continue;
			if(!level.getWallTile(x, y).isEmpty())
				continue;
			if(levelGenRand() % 4 == 0 && (x + y) % 2 == 0)
				level.setWallTile(x, y, "dirt");
			if(levelGenRand() % 3 == 0 && (y % 3 == 0 || x % 3 == 0))
				level.setWallTile(x, y, "dirt");
			if(x % 3 == 0 && y % 3 == 0 && levelGenRand() % 32 == 0)
				level.setWallTile(x, y, "crate");
		}
	}

	std::vector<Room> dungeonRooms;
	// Create the exit room
	createExitRoom(level, exitRoom);
	dungeonRooms.push_back(exitRoom);
	dungeonRooms.push_back(Room(0, 0, 3, 3));
	for(const auto &room : emptyRooms) {
		if(levelGenRand() % 5 == 0 && room.halfw > 2 && room.halfh > 2) {
			bool intersects = false;
			for(const auto &prevRoom : dungeonRooms)
				intersects = intersects || room.intersects(prevRoom);

			if(!intersects) {
				dungeonRooms.push_back(room);
				createDungeonRoom(level, room, "brick", "stone_floor");
			}
		}

		if(room.intersects(exitRoom))
			continue;

		int crateCount = levelGenRand() % 4;
		for(int i = 0; i < crateCount; i++) {
			int x = levelGenRand() % (room.halfw * 2 + 1) + room.x - room.halfw,
				y = levelGenRand() % (room.halfh * 2 + 1) + room.y - room.halfh;
			if(level.getWallTile(x, y).tileId == tile("brick").tileId)
				continue;
			if(x == room.x && y == room.y)
				continue;
			int randval = levelGenRand() % 40;
			if(randval == 0)
				level.setWallTile(x, y, "free_item");
			else if(randval < 12)
				level.setWallTile(x, y, "item");
			else
				level.setWallTile(x, y, "crate");
		}
	}

	// Spawn enemies
	std::set<std::pair<int, int>> cannotSpawn;
	for(int x = -CAVE_SIZE; x <= CAVE_SIZE; x++) {
		for(int y = -CAVE_SIZE; y <= CAVE_SIZE; y++) {
			if(!level.getWallTile(x, y).isEmpty())
				continue;
			if(cannotSpawn.count({ x, y }))
				continue;
			if(abs(x) <= 8 && abs(y) <= 8)
				continue;
			if(level.getFloorTile(x, y).tileId == tile("teleporter").tileId)
				continue;
			
			bool canSpawnEnemy = false;
			if(level.getFloorTile(x, y).tileId == tile("stone_floor").tileId)
				canSpawnEnemy = (levelGenRand() % 24 == 0);
			else
				canSpawnEnemy = (levelGenRand() % 48 == 0);

			if(canSpawnEnemy) {
				spawnEnemy(genLevel, x, y, levelGenRand());
				for(int dx = -1; dx <= 1; dx++)
					for(int dy = -1; dy <= 1; dy++)
						cannotSpawn.insert({ x + dx, y + dy });
			}
		}
	}

	// Spawn in goo ore and other features
	for(int x = -CAVE_SIZE; x <= CAVE_SIZE; x++) {
		for(int y = -CAVE_SIZE; y <= CAVE_SIZE; y++) {
			if(level.getWallTile(x, y).tileId == tile("dirt").tileId) {
				if(levelGenRand() % 100 == 0) {
					level.setWallTile(x, y, "goo_ore");
					continue;
				}

				// Spawn item boxes
				int randval = levelGenRand() % 500;
				if(randval == 0) {
					level.setWallTile(x, y, "free_item");
					continue;
				}
				else if(randval < 5) {
					level.setWallTile(x, y, "item");
					continue;
				}
			}
		}
	}

	// Spawn goo ore veins
	for(int x = -CAVE_SIZE; x <= CAVE_SIZE; x++) {
		for(int y = -CAVE_SIZE; y <= CAVE_SIZE; y++) {
			if(level.getWallTile(x, y).tileId == tile("dirt").tileId
				&& levelGenRand() % 4 == 0) {
				// Check if it's adjacent to a goo ore
				if(isAdjacentTo(level, x, y, tile("goo_ore").tileId))
					level.setWallTile(x, y, tile("goo_ore"));
			}
		}
	}

	genLevel.waveWeights = CAVE_WAVE_WEIGHTS;

	return genLevel;
}
