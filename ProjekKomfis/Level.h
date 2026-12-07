#pragma once
#include <string>
#include <vector>
#include <random>
#include "Math.h"

const float kCellSize = 250.0f;
const float kFloorZ = -100.0f;
const float kWallHeight = 500.0f;

struct Room
{
	char mId;
	std::string mName;
	int mEnemyCount;
	Vector3 mTint;
	std::vector<int> mCells;
};

class Level
{
public:
	Level();

	bool Load(const std::string& fileName);

	int GetWidth() const { return mWidth; }
	int GetHeight() const { return mHeight; }

	bool IsWall(int row, int col) const;
	bool IsFloor(int row, int col) const { return !IsWall(row, col); }
	bool IsVisibleWall(int row, int col) const;

	int GetRoomAtCell(int row, int col) const;
	int GetRoomAt(const Vector3& pos) const;
	int GetRoomNear(int row, int col) const;

	Vector3 CellCenter(int row, int col) const;
	bool WorldToCell(const Vector3& pos, int& outRow, int& outCol) const;

	const std::vector<Room>& GetRooms() const { return mRooms; }
	const Vector3& GetPlayerStart() const { return mPlayerStart; }
	const Vector3& GetCorridorTint() const { return mCorridorTint; }

	bool RandomPointInRoom(int roomIndex, std::mt19937& rng,
		bool requireOpen, Vector3& outPos) const;
private:
	bool IsOpenCell(int row, int col) const;

	std::vector<std::string> mGrid;
	std::vector<int> mCellRoom;
	std::vector<Room> mRooms;
	Vector3 mPlayerStart;
	Vector3 mCorridorTint;
	int mWidth;
	int mHeight;
};
