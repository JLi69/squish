#pragma once

#include "tilemap.hpp"
#include "gfx.hpp"
#include "animation.hpp"
#include "particles.hpp"
#include <map>
#include <set>
#include <stack>

constexpr int DISCOVER_RADIUS = 10;

struct PushedTile {
	// Vao that should be displayed for this tile
	gfx::Vao vao;	
	AnimationValue translateX, translateY;
	int destinationX, destinationY;
	Tile tile;
	PushedTile(int startx, int starty, int dirx, int diry, Tile t);
};

enum LevelUpdateType {
	DESTROY,
	TRANSFORM_WALL,
	TRANSFORM_FLOOR,
};

struct LevelUpdate {
	struct {
		int x, y;
	} position;
	Tile newTile = Tile();
	LevelUpdateType updateType;
	LevelUpdate(int px, int py, LevelUpdateType update);
};

struct UpdatedTile {
	LevelUpdateType type;
	int x, y;
	uint16_t tileId;
};

class Level {
	TileMap floorTiles;
	TileMap wallTiles;
	// Stores which tiles are visible to the player
	std::vector<bool> discovered;
	std::map<std::pair<int, int>, PushedTile> pushedTiles;
	std::map<std::pair<int, int>, float> distToPlayer;
	std::map<std::pair<int, int>, float> distToPlayerThruTiles;
public:
	bool lobby = false;

	// Constructor
	Level(int lx, int by, int rx, int ty);

	void setFloorTile(int x, int y, Tile tile);
	void setFloorTile(int x, int y, const std::string tileName);
	Tile getFloorTile(int x, int y) const;

	void setWallTile(int x, int y, Tile tile);
	void setWallTile(int x, int y, const std::string tileName);
	Tile getWallTile(int x, int y) const;

	int getLeftX() const;
	int getRightX() const;
	int getBottomY() const;
	int getTopY() const;

	int getWidth() const;
	int getHeight() const;

	void addPushedBlock(int x, int y, int dirx, int diry, Tile tile);
	void clearBlocked(int x, int y);
	bool isBlocked(int x, int y) const;
	void updatePushedTiles(float dt, std::set<std::pair<int, int>> &chunksToUpdate);
	const std::map<std::pair<int, int>, PushedTile> &getPushedTiles() const;

	void updateDistToPlayerMap(int playerx, int playery, int maxDepth);
	float getDistToPlayer(int x, int y) const;
	float getDistToPlayerThruTiles(int x, int y) const;

	std::vector<UpdatedTile> applyLevelUpdates(
		std::stack<LevelUpdate> &levelUpdates,
		std::set<std::pair<int, int>> &chunksToUpdate,
		ParticleList &particles
	);

	bool getDiscovered(int x, int y) const;
	// Mark a tile as visible for the map
	void discover(int x, int y);
	// 'Discovers' tiles around a position in a circle
	void discoverTiles(int x, int y, int radius);
};
