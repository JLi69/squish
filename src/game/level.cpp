#include "level.hpp"
#include "tilemap_gfx.hpp"
#include <queue>

PushedTile::PushedTile(int startx, int starty, int dirx, int diry, Tile t) {
	translateX = AnimationValue(
		float(startx), 
		float(startx + dirx), 
		TRANSLATION_ANIMATION_LENGTH
	);
	translateY = AnimationValue(
		float(starty),
		float(starty + diry),
		TRANSLATION_ANIMATION_LENGTH
	);

	destinationX = startx + dirx;
	destinationY = starty + diry;

	tile = t;
}

LevelUpdate::LevelUpdate(int px, int py, LevelUpdateType update) {
	x = px;
	y = py;
	updateType = update;
}

Level::Level(int lx, int by, int rx, int ty) {
	floorTiles = TileMap(lx, by, rx, ty);
	wallTiles = TileMap(lx, by, rx, ty);
}

void Level::setFloorTile(int x, int y, Tile tile) {
	floorTiles.setTile(x, y, tile);
}

void Level::setFloorTile(int x, int y, const std::string tileName) {
	floorTiles.setTile(x, y, tileName);
}

Tile Level::getFloorTile(int x, int y) const {
	return floorTiles.getTile(x, y);
}

void Level::setWallTile(int x, int y, Tile tile) {
	wallTiles.setTile(x, y, tile);
}

void Level::setWallTile(int x, int y, const std::string tileName) {
	wallTiles.setTile(x, y, tileName);
}

Tile Level::getWallTile(int x, int y) const {
	return wallTiles.getTile(x, y);
}

int Level::getLeftX() const {
	return std::min(floorTiles.getLeftX(), wallTiles.getLeftX());
}

int Level::getRightX() const {
	return std::max(floorTiles.getRightX(), wallTiles.getRightX());
}

int Level::getBottomY() const {
	return std::min(floorTiles.getBottomY(), wallTiles.getBottomY());
}

int Level::getTopY() const {
	return std::max(floorTiles.getTopY(), wallTiles.getTopY());
}

void Level::addPushedBlock(int x, int y, int dirx, int diry, Tile tile) {
	PushedTile pushedTile = PushedTile(x, y, dirx, diry, tile);
	pushedTile.vao = genWallTileVao(tile);
	pushedTiles.insert({{ x, y }, pushedTile });
}

void Level::clearBlocked(int x, int y) {
	const PushedTile &pushedTile = pushedTiles.at({ x, y });
	glDeleteVertexArrays(1, &pushedTile.vao.vaoid);
	glDeleteBuffers(pushedTile.vao.buffers.size(), &pushedTile.vao.buffers[0]);
	pushedTiles.erase({ x, y });
}

bool Level::isBlocked(int x, int y) const {
	return pushedTiles.count({ x, y }) > 0;
}

void Level::updatePushedTiles(float dt, std::set<std::pair<int ,int>> &chunksToUpdate) {
	std::vector<std::pair<int, int>> toClear;
	for(auto &pair : pushedTiles) {
		PushedTile &pushedTile = pair.second;
		pushedTile.translateX.update(dt);
		pushedTile.translateY.update(dt);
		if(pushedTile.translateX.time >= 1.0f || pushedTile.translateY.time >= 1.0f) {
			std::pair<int, int> pos = pair.first;
			toClear.push_back(pos);
			setWallTile(pushedTile.destinationX, pushedTile.destinationY, pushedTile.tile);

			for(int dx = -1; dx <= 1; dx++) {
				for(int dy = -1; dy <= 1; dy++) {
					std::pair<int, int> chunkpos;
					chunkpos.first = tileToChunkCoord(pushedTile.destinationX + dx);
					chunkpos.second = tileToChunkCoord(pushedTile.destinationY + dy);
					chunksToUpdate.insert(chunkpos);
				}
			}	
		}
	}

	for(const auto &pos : toClear) {
		clearBlocked(pos.first, pos.second);
	}
}

const std::map<std::pair<int, int>, PushedTile>& Level::getPushedTiles() const {
	return pushedTiles;
}

void Level::updateDistToPlayerMap(int playerx, int playery, int maxDepth) {
	distToPlayer.clear();
	distToPlayerThruTiles.clear();

	struct BFSQueueItem {
		int x, y;
		uint32_t dist;
	};

	std::queue<BFSQueueItem> bfsQueue;
	bfsQueue.push({ .x = playerx, .y = playery, .dist = 0 });

	const int DIFF_X[] = { 1, -1, 0, 0 };
	const int DIFF_Y[] = { 0, 0, 1, -1 };
	
	// Set the distances from the player based on whether it is possible to
	// directly access the player's position without breaking any tiles
	while(!bfsQueue.empty()) {
		BFSQueueItem top = bfsQueue.front();
		bfsQueue.pop();
		if(top.dist > maxDepth)
			continue;
		if(distToPlayer.count({ top.x, top.y }))
			continue;
		if(!getWallTile(top.x, top.y).isEmpty())
			continue;
		distToPlayer[{ top.x, top.y }] = top.dist;
		for(int i = 0; i < 4; i++) {
			int adjx = top.x + DIFF_X[i],
				adjy = top.y + DIFF_Y[i];
			if(distToPlayer.count({ adjx, adjy }) && distToPlayer.at({ adjx, adjy }) <= top.dist + 1)
				continue;
			bfsQueue.push({ 
				.x = top.x + DIFF_X[i], 
				.y = top.y + DIFF_Y[i],
				.dist = top.dist + 1,
			});
		}
	}

	// Set the distances but it might be required to break some tiles	
	bfsQueue.push({ .x = playerx, .y = playery, .dist = 0 });
	while(!bfsQueue.empty()) {
		BFSQueueItem top = bfsQueue.front();
		bfsQueue.pop();
		if(top.dist > maxDepth)
			continue;
		if(distToPlayerThruTiles.count({ top.x, top.y }))
			continue;
		if(!getWallTile(top.x, top.y).enemiesCanDestroy 
			&& !getWallTile(top.x, top.y).isEmpty())
			continue;
		distToPlayerThruTiles[{ top.x, top.y }] = top.dist;
		for(int i = 0; i < 4; i++) {
			int adjx = top.x + DIFF_X[i],
				adjy = top.y + DIFF_Y[i];
			if(distToPlayerThruTiles.count({ adjx, adjy }) 
				&& distToPlayerThruTiles.at({ adjx, adjy }) <= top.dist + 1)
				continue;
			bfsQueue.push({ 
				.x = top.x + DIFF_X[i], 
				.y = top.y + DIFF_Y[i],
				.dist = top.dist + 1,
			});
		}
	}
}

uint32_t Level::getDistToPlayer(int x, int y) const {
	if(!distToPlayer.count({ x, y }))
		return UINT32_MAX;
	return distToPlayer.at({ x, y });
}

uint32_t Level::getDistToPlayerThruTiles(int x, int y) const {
	if(!distToPlayerThruTiles.count({ x, y }))
		return UINT32_MAX;
	return distToPlayerThruTiles.at({ x, y });
}

void Level::applyLevelUpdates(
	std::stack<LevelUpdate> &levelUpdates,
	std::set<std::pair<int, int>> &chunksToUpdate,
	ParticleList &particles
) {
	while(!levelUpdates.empty()) {
		LevelUpdate update = levelUpdates.top();
		const Tile tile = getWallTile(update.x, update.y);

		switch(update.updateType) {
		case LevelUpdateType::DESTROY:
			if(!tile.indestructible && !tile.isEmpty()) {
				setWallTile(update.x, update.y, Tile());
				addTileParticles(
					particles,
					rand() % 8 + 8,
					glm::vec2(float(update.x) + 0.5f, float(update.y) + 0.5f),
					tile
				);
			}
			
			for(int dx = -1; dx <= 1; dx++) {
				for(int dy = -1; dy <= 1; dy++) {
					int x = update.x + dx,
						y = update.y + dy;
					if(!pushedTiles.count({ x, y }))
						continue;
					PushedTile pushed = pushedTiles.at({ x, y });
					glm::vec2 pushedPos = glm::vec2(
						pushed.translateX.value() + 0.5f,
						pushed.translateY.value() + 0.5f
					);
					bool destroy = pushed.destinationX == update.x && pushed.destinationY == update.y;
					destroy = destroy || (dx == 0 && dy == 0);
					if(destroy) {
						addTileParticles(particles, rand() % 8 + 8, pushedPos, pushed.tile);
						pushedTiles.erase({ x, y });
					}
				}
			}	
			
			for(int x = update.x - 1; x <= update.x + 1; x++) {
				for(int y = update.y - 1; y <= update.y + 1; y++) {
					std::pair<int, int> chunkpos;
					chunkpos.first = tileToChunkCoord(x);
					chunkpos.second = tileToChunkCoord(y);
					chunksToUpdate.insert(chunkpos);	
				}
			}
			break;
		case LevelUpdateType::PUSH:
			break;
		}
		levelUpdates.pop();
	}
}
