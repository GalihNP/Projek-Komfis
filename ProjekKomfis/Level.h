// ----------------------------------------------------------------
// Multi-room level loaded from a text file (Assets/Level.txt)
//
// The map is a grid of 250x250 cells:
//   '#'      = solid wall
//   '.'      = corridor floor
//   'A'..'Z' = floor that belongs to the room with that letter
//   'P'      = player start (floor; belongs to the neighbouring room)
// Rooms are described with ROOM lines (name, enemy count, color tint).
// ----------------------------------------------------------------

#pragma once
#include <string>
#include <vector>
#include <random>
#include "Math.h"

// Size of one map cell in world units
const float kCellSize = 250.0f;
// Height of the floor surface
const float kFloorZ = -100.0f;
// Wall height (floor to ceiling)
const float kWallHeight = 500.0f;

struct Room
{
	char mId;
	std::string mName;
	// How many enemies to spawn in this room
	int mEnemyCount;
	// Color multiplier for this room's floor/walls
	Vector3 mTint;
	// Indices (row * width + col) of all floor cells in the room
	std::vector<int> mCells;
};

class Level
{
public:
	Level();

	bool Load(const std::string& fileName);

	int GetWidth() const { return mWidth; }
	int GetHeight() const { return mHeight; }

	// Out-of-range cells count as walls
	bool IsWall(int row, int col) const;
	bool IsFloor(int row, int col) const { return !IsWall(row, col); }
	// True if a wall cell touches any floor cell (only those need geometry)
	bool IsVisibleWall(int row, int col) const;

	// Room index for a floor cell, or -1 for corridors / walls
	int GetRoomAtCell(int row, int col) const;
	// Room index at a world position, or -1
	int GetRoomAt(const Vector3& pos) const;
	// For coloring walls: the room of an adjacent floor cell (or -1)
	int GetRoomNear(int row, int col) const;

	// World position of the center of a cell, at floor height
	Vector3 CellCenter(int row, int col) const;
	// World position -> cell. Returns false if outside the map
	bool WorldToCell(const Vector3& pos, int& outRow, int& outCol) const;

	const std::vector<Room>& GetRooms() const { return mRooms; }
	const Vector3& GetPlayerStart() const { return mPlayerStart; }
	const Vector3& GetCorridorTint() const { return mCorridorTint; }

	// Random floor position inside a room. With requireOpen, only
	// cells with no walls in any of the 8 neighbours are used.
	bool RandomPointInRoom(int roomIndex, std::mt19937& rng,
		bool requireOpen, Vector3& outPos) const;
private:
	bool IsOpenCell(int row, int col) const;

	std::vector<std::string> mGrid;
	// Room index for every cell (-1 = none)
	std::vector<int> mCellRoom;
	std::vector<Room> mRooms;
	Vector3 mPlayerStart;
	Vector3 mCorridorTint;
	int mWidth;
	int mHeight;
};
