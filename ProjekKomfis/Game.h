#pragma once
#include <unordered_map>
#include <string>
#include <vector>
#include <random>
#include "Math.h"
#include "SoundEvent.h"
#include <SDL/SDL_types.h>

class Game
{
public:
	Game();
	bool Initialize();
	void RunLoop();
	void Shutdown();

	void AddActor(class Actor* actor);
	void RemoveActor(class Actor* actor);

	class Renderer* GetRenderer() { return mRenderer; }
	class AudioSystem* GetAudioSystem() { return mAudioSystem; }
	class PhysWorld* GetPhysWorld() { return mPhysWorld; }
	class HUD* GetHUD() { return mHUD; }

	const std::vector<class UIScreen*>& GetUIStack() { return mUIStack; }
	void PushUI(class UIScreen* screen);

	class PlayerActor* GetPlayer() { return mPlayer; }

	enum GameState
	{
		EGameplay,
		EPaused,
		EQuit
	};

	GameState GetState() const { return mGameState; }
	void SetState(GameState state) { mGameState = state; }

	class Font* GetFont(const std::string& fileName);

	void LoadText(const std::string& fileName);
	const std::string& GetText(const std::string& key);

	class Skeleton* GetSkeleton(const std::string& fileName);

	class Animation* GetAnimation(const std::string& fileName);
	void AddPlane(class PlaneActor* plane);
	void RemovePlane(class PlaneActor* plane);
	std::vector<class PlaneActor*>& GetPlanes() { return mPlanes; }

	class Level* GetLevel() { return mLevel; }
	std::mt19937& GetRandom() { return mRandom; }
	void AddWall(class WallActor* wall);
	void RemoveWall(class WallActor* wall);
	void AddEnemy(class EnemyActor* enemy);
	void RemoveEnemy(class EnemyActor* enemy);
	const std::vector<class EnemyActor*>& GetEnemies() const { return mEnemies; }
	void ResolveWallCollisions(class Actor* actor, class BoxComponent* box);
	void AlertRoom(int room, const Vector3& lastSeenPos);
	void OnEnemyKilled(class EnemyActor* enemy);
	void OnPlayerDied();
	void RequestRestart() { mRestartRequested = true; }
	int GetKills() const { return mKills; }
	int GetTotalEnemies() const { return mTotalEnemies; }
	float GetMissionTime() const { return mMissionTime; }
private:
	void ProcessInput();
	void HandleKeyPress(int key);
	void UpdateGame();
	void GenerateOutput();
	void LoadData();
	void UnloadData();
	void LoadLevel();
	void UnloadLevel();
	void BuildLevelGeometry();
	void SpawnEnemies();

	std::vector<class Actor*> mActors;
	std::vector<class UIScreen*> mUIStack;
	std::unordered_map<std::string, class Font*> mFonts;
	std::unordered_map<std::string, class Skeleton*> mSkeletons;
	std::unordered_map<std::string, class Animation*> mAnims;

	std::unordered_map<std::string, std::string> mText;
	std::vector<class Actor*> mPendingActors;

	class Renderer* mRenderer;
	class AudioSystem* mAudioSystem;
	class PhysWorld* mPhysWorld;
	class HUD* mHUD;

	Uint32 mTicksCount;
	GameState mGameState;
	bool mUpdatingActors;

	class PlayerActor* mPlayer;
	std::vector<class PlaneActor*> mPlanes;
	std::vector<class WallActor*> mWalls;
	std::vector<class EnemyActor*> mEnemies;
	class Level* mLevel;
	std::mt19937 mRandom;
	std::vector<int> mRoomAlive;
	int mTotalEnemies;
	int mKills;
	float mMissionTime;
	float mEndTimer;
	bool mMissionOver;
	bool mVictory;
	bool mRestartRequested;
	class SpriteComponent* mCrosshair;
};
