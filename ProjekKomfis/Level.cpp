// ----------------------------------------------------------------
// Multi-room level loaded from a text file
// ----------------------------------------------------------------

#include "Level.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <SDL/SDL_log.h>

Level::Level()
	:mPlayerStart(Vector3::Zero)
	,mCorridorTint(0.8f, 0.8f, 0.8f)
	,mWidth(0)
	,mHeight(0)
{
}

bool Level::Load(const std::string& fileName)
{
	std::ifstream file(fileName);
	if (!file.is_open())
	{
		SDL_Log("Level file %s not found", fileName.c_str());
		return false;
	}

	mGrid.clear();
	mRooms.clear();
	bool inMap = false;
	std::string line;
	while (std::getline(file, line))
	{
		// Strip Windows line endings
		if (!line.empty() && line.back() == '\r')
		{
			line.pop_back();
		}

		if (inMap)
		{
			if (!line.empty())
			{
				mGrid.emplace_back(line);
			}
			continue;
		}

		std::istringstream ss(line);
		std::string keyword;
		ss >> keyword;
		if (keyword.empty() || keyword[0] == ';')
		{
			continue;
		}
		else if (keyword == "ROOM")
		{
			// ROOM <letter> <enemies> <r> <g> <b> <name...>
			Room room;
			ss >> room.mId >> room.mEnemyCount
				>> room.mTint.x >> room.mTint.y >> room.mTint.z;
			std::getline(ss, room.mName);
			size_t first = room.mName.find_first_not_of(" \t");
			room.mName = (first == std::string::npos) ? "" : room.mName.substr(first);
			if (ss.fail() && room.mName.empty())
			{
				SDL_Log("Bad ROOM line in %s: %s", fileName.c_str(), line.c_str());
				continue;
			}
			mRooms.emplace_back(room);
		}
		else if (keyword == "CORRIDOR")
		{
			ss >> mCorridorTint.x >> mCorridorTint.y >> mCorridorTint.z;
		}
		else if (keyword == "MAP")
		{
			inMap = true;
		}
	}

	if (mGrid.empty())
	{
		SDL_Log("Level %s has no MAP section", fileName.c_str());
		return false;
	}

	mHeight = static_cast<int>(mGrid.size());
	mWidth = 0;
	for (auto& row : mGrid)
	{
		mWidth = (std::max)(mWidth, static_cast<int>(row.size()));
	}
	// Pad short rows with walls
	for (auto& row : mGrid)
	{
		row.resize(mWidth, '#');
	}

	// Assign every floor cell to a room
	mCellRoom.assign(mWidth * mHeight, -1);
	bool foundStart = false;
	for (int r = 0; r < mHeight; r++)
	{
		for (int c = 0; c < mWidth; c++)
		{
			char ch = mGrid[r][c];
			if (ch == 'P')
			{
				mPlayerStart = CellCenter(r, c);
				foundStart = true;
			}
			for (size_t i = 0; i < mRooms.size(); i++)
			{
				if (mRooms[i].mId == ch)
				{
					mCellRoom[r * mWidth + c] = static_cast<int>(i);
					mRooms[i].mCells.emplace_back(r * mWidth + c);
					break;
				}
			}
		}
	}

	// The 'P' cell belongs to whichever room surrounds it
	for (int r = 0; r < mHeight; r++)
	{
		for (int c = 0; c < mWidth; c++)
		{
			if (mGrid[r][c] == 'P')
			{
				int room = GetRoomNear(r, c);
				if (room >= 0)
				{
					mCellRoom[r * mWidth + c] = room;
					mRooms[room].mCells.emplace_back(r * mWidth + c);
				}
			}
		}
	}

	if (!foundStart)
	{
		SDL_Log("Level %s has no player start 'P'", fileName.c_str());
	}
	return true;
}

bool Level::IsWall(int row, int col) const
{
	if (row < 0 || row >= mHeight || col < 0 || col >= mWidth)
	{
		return true;
	}
	return mGrid[row][col] == '#';
}

bool Level::IsVisibleWall(int row, int col) const
{
	if (!IsWall(row, col))
	{
		return false;
	}
	for (int dr = -1; dr <= 1; dr++)
	{
		for (int dc = -1; dc <= 1; dc++)
		{
			if (IsFloor(row + dr, col + dc))
			{
				return true;
			}
		}
	}
	return false;
}

bool Level::IsOpenCell(int row, int col) const
{
	for (int dr = -1; dr <= 1; dr++)
	{
		for (int dc = -1; dc <= 1; dc++)
		{
			if (IsWall(row + dr, col + dc))
			{
				return false;
			}
		}
	}
	return true;
}

int Level::GetRoomAtCell(int row, int col) const
{
	if (row < 0 || row >= mHeight || col < 0 || col >= mWidth)
	{
		return -1;
	}
	return mCellRoom[row * mWidth + col];
}

int Level::GetRoomAt(const Vector3& pos) const
{
	int r, c;
	if (WorldToCell(pos, r, c))
	{
		return GetRoomAtCell(r, c);
	}
	return -1;
}

int Level::GetRoomNear(int row, int col) const
{
	// Prefer direct neighbours, then diagonals
	static const int offsets[8][2] = {
		{ -1, 0 }, { 1, 0 }, { 0, -1 }, { 0, 1 },
		{ -1, -1 }, { -1, 1 }, { 1, -1 }, { 1, 1 }
	};
	for (auto& o : offsets)
	{
		int room = GetRoomAtCell(row + o[0], col + o[1]);
		if (room >= 0)
		{
			return room;
		}
	}
	return -1;
}

// Map rows go "up" the screen = +X (forward at start), columns go right = +Y.
// The map is centered on the world origin.
Vector3 Level::CellCenter(int row, int col) const
{
	float x = (mHeight * 0.5f - row - 0.5f) * kCellSize;
	float y = (col - mWidth * 0.5f + 0.5f) * kCellSize;
	return Vector3(x, y, kFloorZ);
}

bool Level::WorldToCell(const Vector3& pos, int& outRow, int& outCol) const
{
	float r = mHeight * 0.5f - pos.x / kCellSize;
	float c = pos.y / kCellSize + mWidth * 0.5f;
	if (r < 0.0f || c < 0.0f)
	{
		return false;
	}
	outRow = static_cast<int>(r);
	outCol = static_cast<int>(c);
	return outRow < mHeight && outCol < mWidth;
}

bool Level::RandomPointInRoom(int roomIndex, std::mt19937& rng,
	bool requireOpen, Vector3& outPos) const
{
	if (roomIndex < 0 || roomIndex >= static_cast<int>(mRooms.size()))
	{
		return false;
	}
	const Room& room = mRooms[roomIndex];
	std::vector<int> candidates;
	for (int cell : room.mCells)
	{
		if (!requireOpen || IsOpenCell(cell / mWidth, cell % mWidth))
		{
			candidates.emplace_back(cell);
		}
	}
	// Small rooms may have no fully open cells; fall back to any cell
	if (candidates.empty())
	{
		candidates = room.mCells;
	}
	if (candidates.empty())
	{
		return false;
	}

	std::uniform_int_distribution<size_t> pick(0, candidates.size() - 1);
	int cell = candidates[pick(rng)];
	outPos = CellCenter(cell / mWidth, cell % mWidth);
	// Jitter inside the cell so enemies don't line up on a grid
	std::uniform_real_distribution<float> jitter(-60.0f, 60.0f);
	outPos.x += jitter(rng);
	outPos.y += jitter(rng);
	return true;
}
