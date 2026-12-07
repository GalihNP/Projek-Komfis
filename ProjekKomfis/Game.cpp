// ----------------------------------------------------------------
// From Game Programming in C++ by Sanjay Madhav
// Copyright (C) 2017 Sanjay Madhav. All rights reserved.
// 
// Released under the BSD License
// See LICENSE in root directory for full details.
// ----------------------------------------------------------------

#include "Game.h"
#include <algorithm>
#include "Renderer.h"
#include "AudioSystem.h"
#include "PhysWorld.h"
#include "Actor.h"
#include "UIScreen.h"
#include "HUD.h"
#include "MeshComponent.h"
#include "PlayerActor.h"
#include "PlayerCamera.h"
#include "EnemyActor.h"
#include "WallActor.h"
#include "BoxComponent.h"
#include "Level.h"
#include "GameOverScreen.h"
#include "PlaneActor.h"
#include "PauseMenu.h"
#include <SDL/SDL.h>
#include <SDL/SDL_ttf.h>
#include "Font.h"
#include <fstream>
#include <sstream>
#include <rapidjson/document.h>
#include "Skeleton.h"
#include "Animation.h"

Game::Game()
:mRenderer(nullptr)
,mAudioSystem(nullptr)
,mPhysWorld(nullptr)
,mGameState(EGameplay)
,mUpdatingActors(false)
,mHUD(nullptr)
,mPlayer(nullptr)
,mLevel(nullptr)
,mRandom(std::random_device{}())
,mTotalEnemies(0)
,mKills(0)
,mMissionTime(0.0f)
,mEndTimer(0.0f)
,mMissionOver(false)
,mVictory(false)
,mRestartRequested(false)
{
	
}

bool Game::Initialize()
{
	if (SDL_Init(SDL_INIT_VIDEO|SDL_INIT_AUDIO) != 0)
	{
		SDL_Log("Unable to initialize SDL: %s", SDL_GetError());
		return false;
	}

	// Create the renderer
	mRenderer = new Renderer(this);
	if (!mRenderer->Initialize(1024.0f, 768.0f))
	{
		SDL_Log("Failed to initialize renderer");
		delete mRenderer;
		mRenderer = nullptr;
		return false;
	}

	// Create the audio system
	mAudioSystem = new AudioSystem(this);
	if (!mAudioSystem->Initialize())
	{
		SDL_Log("Failed to initialize audio system");
		mAudioSystem->Shutdown();
		delete mAudioSystem;
		mAudioSystem = nullptr;
		return false;
	}

	// Create the physics world
	mPhysWorld = new PhysWorld(this);
	
	// Initialize SDL_ttf
	if (TTF_Init() != 0)
	{
		SDL_Log("Failed to initialize SDL_ttf");
		return false;
	}

	LoadData();

	mTicksCount = SDL_GetTicks();
	
	return true;
}

void Game::RunLoop()
{
	while (mGameState != EQuit)
	{
		ProcessInput();
		UpdateGame();
		GenerateOutput();
	}
}

void Game::AddPlane(PlaneActor* plane)
{
	mPlanes.emplace_back(plane);
}

void Game::RemovePlane(PlaneActor* plane)
{
	auto iter = std::find(mPlanes.begin(), mPlanes.end(), plane);
	mPlanes.erase(iter);
}

void Game::ProcessInput()
{
	SDL_Event event;
	while (SDL_PollEvent(&event))
	{
		switch (event.type)
		{
			case SDL_QUIT:
				mGameState = EQuit;
				break;
			// This fires when a key's initially pressed
			case SDL_KEYDOWN:
				if (!event.key.repeat)
				{
					if (mGameState == EGameplay)
					{
						HandleKeyPress(event.key.keysym.sym);
					}
					else if (!mUIStack.empty())
					{
						mUIStack.back()->
							HandleKeyPress(event.key.keysym.sym);
					}
				}
				break;
			case SDL_MOUSEBUTTONDOWN:
				if (mGameState == EGameplay)
				{
					HandleKeyPress(event.button.button);
				}
				else if (!mUIStack.empty())
				{
					mUIStack.back()->
						HandleKeyPress(event.button.button);
				}
				break;
			default:
				break;
		}
	}
	
	const Uint8* state = SDL_GetKeyboardState(NULL);
	if (mGameState == EGameplay)
	{
		for (auto actor : mActors)
		{
			if (actor->GetState() == Actor::EActive)
			{
				actor->ProcessInput(state);
			}
		}
	}
	else if (!mUIStack.empty())
	{
		mUIStack.back()->ProcessInput(state);
	}
}

void Game::HandleKeyPress(int key)
{
	switch (key)
	{
	case SDLK_ESCAPE:
		// Create pause menu
		new PauseMenu(this);
		break;
	case '-':
	{
		// Reduce master volume
		float volume = mAudioSystem->GetBusVolume("bus:/");
		volume = Math::Max(0.0f, volume - 0.1f);
		mAudioSystem->SetBusVolume("bus:/", volume);
		break;
	}
	case '=':
	{
		// Increase master volume
		float volume = mAudioSystem->GetBusVolume("bus:/");
		volume = Math::Min(1.0f, volume + 0.1f);
		mAudioSystem->SetBusVolume("bus:/", volume);
		break;
	}
	case '1':
	{
		// Load English text
		LoadText("Assets/English.gptext");
		break;
	}
	case '2':
	{
		// Load Russian text
		LoadText("Assets/Russian.gptext");
		break;
	}
	case SDLK_v:
	case SDLK_F5:
		// Switch between third person and first person
		if (mPlayer)
		{
			mPlayer->ToggleCameraMode();
		}
		break;
	case SDL_BUTTON_LEFT:
	{
		// (Shooting is handled in PlayerActor so holding fires continuously)
		break;
	}
	default:
		break;
	}
}

void Game::UpdateGame()
{
	// Compute delta time
	// Wait until 16ms has elapsed since last frame
	while (!SDL_TICKS_PASSED(SDL_GetTicks(), mTicksCount + 16))
		;

	float deltaTime = (SDL_GetTicks() - mTicksCount) / 1000.0f;
	if (deltaTime > 0.05f)
	{
		deltaTime = 0.05f;
	}
	mTicksCount = SDL_GetTicks();

	// Restart requested from the game over screen?
	if (mRestartRequested)
	{
		mRestartRequested = false;
		UnloadLevel();
		LoadLevel();
	}

	if (mGameState == EGameplay)
	{
		if (!mMissionOver)
		{
			mMissionTime += deltaTime;
		}
		else if (mEndTimer > 0.0f)
		{
			mEndTimer -= deltaTime;
			if (mEndTimer <= 0.0f)
			{
				new GameOverScreen(this, mVictory);
			}
		}

		// Update all actors
		mUpdatingActors = true;
		for (auto actor : mActors)
		{
			actor->Update(deltaTime);
		}
		mUpdatingActors = false;

		// Move any pending actors to mActors
		for (auto pending : mPendingActors)
		{
			pending->ComputeWorldTransform();
			mActors.emplace_back(pending);
		}
		mPendingActors.clear();

		// Add any dead actors to a temp vector
		std::vector<Actor*> deadActors;
		for (auto actor : mActors)
		{
			if (actor->GetState() == Actor::EDead)
			{
				deadActors.emplace_back(actor);
			}
		}

		// Delete dead actors (which removes them from mActors)
		for (auto actor : deadActors)
		{
			delete actor;
		}
	}

	// Update audio system
	mAudioSystem->Update(deltaTime);
	
	// Update UI screens
	for (auto ui : mUIStack)
	{
		if (ui->GetState() == UIScreen::EActive)
		{
			ui->Update(deltaTime);
		}
	}
	// Delete any UIScreens that are closed
	auto iter = mUIStack.begin();
	while (iter != mUIStack.end())
	{
		if ((*iter)->GetState() == UIScreen::EClosing)
		{
			delete *iter;
			iter = mUIStack.erase(iter);
		}
		else
		{
			++iter;
		}
	}
}

void Game::GenerateOutput()
{
	mRenderer->Draw();
}

void Game::LoadData()
{
	// Load English text
	LoadText("Assets/English.gptext");

	// Setup lights
	// (angled so each wall direction gets a different shade)
	mRenderer->SetAmbientLight(Vector3(0.36f, 0.36f, 0.4f));
	DirectionalLight& dir = mRenderer->GetDirectionalLight();
	dir.mDirection = Vector3::Normalize(Vector3(0.35f, 0.25f, -0.9f));
	dir.mDiffuseColor = Vector3(0.85f, 0.8f, 0.7f);
	dir.mSpecColor = Vector3(0.3f, 0.3f, 0.3f);

	// UI elements
	mHUD = new HUD(this);
	

	// Start music
	mMusicEvent = mAudioSystem->PlayEvent("event:/Music");

	// Enable relative mouse mode for camera look
	SDL_SetRelativeMouseMode(SDL_TRUE);
	// Make an initial call to get relative to clear out
	SDL_GetRelativeMouseState(nullptr, nullptr);

	// Load and build the level (rooms, player, enemies)
	mLevel = new Level();
	if (!mLevel->Load("Assets/Level.txt"))
	{
		SDL_Log("Failed to load Assets/Level.txt");
	}
	LoadLevel();
}

void Game::LoadLevel()
{
	mKills = 0;
	mMissionTime = 0.0f;
	mEndTimer = 0.0f;
	mMissionOver = false;
	mVictory = false;

	BuildLevelGeometry();

	mPlayer = new PlayerActor(this);
	mPlayer->SetPosition(mLevel->GetPlayerStart());
	mPlayer->SetYaw(0.0f);
	mPlayer->ComputeWorldTransform();
	mPlayer->GetCamera()->SnapToTarget();

	SpawnEnemies();
	mHUD->OnLevelStart();
}

void Game::UnloadLevel()
{
	// ~Actor removes itself from these vectors
	while (!mPendingActors.empty())
	{
		delete mPendingActors.back();
	}
	while (!mActors.empty())
	{
		delete mActors.back();
	}
	mPlayer = nullptr;
}

void Game::BuildLevelGeometry()
{
	const Level& level = *mLevel;
	const std::vector<Room>& rooms = level.GetRooms();
	auto tintFor = [&](int room) {
		return room >= 0 ? rooms[room].mTint : level.GetCorridorTint();
	};
	// Planes are 100x100 in the mesh, so this scale makes them one cell
	const float planeScale = kCellSize / 100.0f;
	// Give floor/ceiling collision a bit of thickness
	const AABB planeBox(Vector3(-50.0f, -50.0f, -4.0f), Vector3(50.0f, 50.0f, 4.0f));

	for (int r = 0; r < level.GetHeight(); r++)
	{
		for (int c = 0; c < level.GetWidth(); c++)
		{
			Vector3 center = level.CellCenter(r, c);
			if (level.IsFloor(r, c))
			{
				Vector3 tint = tintFor(level.GetRoomAtCell(r, c));
				// Floor
				PlaneActor* p = new PlaneActor(this);
				p->SetScale(planeScale);
				p->SetPosition(center);
				p->GetBox()->SetObjectBox(planeBox);
				p->GetMeshComp()->SetTint(tint);
				p->ComputeWorldTransform();
				// Ceiling (flipped upside down, a bit darker)
				p = new PlaneActor(this);
				p->SetScale(planeScale);
				p->SetPosition(center + Vector3::UnitZ * kWallHeight);
				p->SetRotation(Quaternion(Vector3::UnitX, Math::Pi));
				p->GetBox()->SetObjectBox(planeBox);
				p->GetMeshComp()->SetTint(tint * 0.7f);
				p->ComputeWorldTransform();
			}
			else if (level.IsVisibleWall(r, c))
			{
				// Stack cubes up to the ceiling
				Vector3 tint = tintFor(level.GetRoomNear(r, c));
				int blocks = static_cast<int>(kWallHeight / kCellSize + 0.5f);
				for (int i = 0; i < blocks; i++)
				{
					WallActor* w = new WallActor(this, tint);
					w->SetPosition(center + Vector3::UnitZ * (kCellSize * (i + 0.5f)));
					// Update the collision box now (casts run before the first frame)
					w->ComputeWorldTransform();
				}
			}
		}
	}
}

void Game::SpawnEnemies()
{
	const std::vector<Room>& rooms = mLevel->GetRooms();
	mRoomAlive.assign(rooms.size(), 0);
	mTotalEnemies = 0;
	std::vector<Vector3> used;
	std::uniform_real_distribution<float> angle(-Math::Pi, Math::Pi);
	// Don't spawn anyone the player can see from the start position,
	// so the mission doesn't begin with a surprise firefight
	const Vector3 startEye = mLevel->GetPlayerStart() + Vector3::UnitZ * 190.0f;
	auto visibleFromStart = [this, &startEye](const Vector3& pos) {
		PhysWorld::CollisionInfo info;
		LineSegment l(startEye, pos + Vector3::UnitZ * 180.0f);
		return !mPhysWorld->SegmentCastFiltered(l, info, [](Actor* a) {
			return dynamic_cast<WallActor*>(a) != nullptr;
		});
	};

	for (size_t i = 0; i < rooms.size(); i++)
	{
		for (int n = 0; n < rooms[i].mEnemyCount; n++)
		{
			// Try a few random spots so enemies don't stack on each other
			Vector3 pos;
			bool found = false;
			for (int attempt = 0; attempt < 60 && !found; attempt++)
			{
				if (!mLevel->RandomPointInRoom(static_cast<int>(i), mRandom, true, pos))
				{
					break;
				}
				found = !visibleFromStart(pos);
				for (const Vector3& other : used)
				{
					if ((other - pos).LengthSq() < 220.0f * 220.0f)
					{
						found = false;
						break;
					}
				}
			}
			if (!found)
			{
				continue;
			}
			used.emplace_back(pos);
			EnemyActor* e = new EnemyActor(this, static_cast<int>(i));
			e->SetPosition(pos);
			e->SetYaw(angle(mRandom));
			mRoomAlive[i]++;
			mTotalEnemies++;
		}
	}
}

void Game::AddWall(WallActor* wall)
{
	mWalls.emplace_back(wall);
}

void Game::RemoveWall(WallActor* wall)
{
	auto iter = std::find(mWalls.begin(), mWalls.end(), wall);
	if (iter != mWalls.end())
	{
		std::iter_swap(iter, mWalls.end() - 1);
		mWalls.pop_back();
	}
}

void Game::AddEnemy(EnemyActor* enemy)
{
	mEnemies.emplace_back(enemy);
}

void Game::RemoveEnemy(EnemyActor* enemy)
{
	auto iter = std::find(mEnemies.begin(), mEnemies.end(), enemy);
	if (iter != mEnemies.end())
	{
		mEnemies.erase(iter);
	}
}

void Game::ResolveWallCollisions(Actor* actor, BoxComponent* box)
{
	actor->ComputeWorldTransform();
	// A few passes handle corners where two walls overlap at once
	for (int pass = 0; pass < 3; pass++)
	{
		bool pushed = false;
		for (WallActor* wall : mWalls)
		{
			const AABB& a = box->GetWorldBox();
			const AABB& b = wall->GetBox()->GetWorldBox();
			if (!Intersect(a, b))
			{
				continue;
			}
			// Smallest push on X or Y that separates the boxes
			float dx1 = b.mMax.x - a.mMin.x;
			float dx2 = b.mMin.x - a.mMax.x;
			float dy1 = b.mMax.y - a.mMin.y;
			float dy2 = b.mMin.y - a.mMax.y;
			float dx = Math::Abs(dx1) < Math::Abs(dx2) ? dx1 : dx2;
			float dy = Math::Abs(dy1) < Math::Abs(dy2) ? dy1 : dy2;
			if (Math::NearZero(dx) || Math::NearZero(dy))
			{
				continue; // just touching
			}
			Vector3 pos = actor->GetPosition();
			if (Math::Abs(dx) <= Math::Abs(dy))
			{
				pos.x += dx;
			}
			else
			{
				pos.y += dy;
			}
			actor->SetPosition(pos);
			actor->ComputeWorldTransform();
			pushed = true;
		}
		if (!pushed)
		{
			break;
		}
	}
}

void Game::AlertRoom(int room, const Vector3& lastSeenPos)
{
	if (room < 0)
	{
		return;
	}
	for (EnemyActor* e : mEnemies)
	{
		if (e->GetRoom() == room && !e->IsDead())
		{
			e->Alert(lastSeenPos);
		}
	}
}

void Game::OnEnemyKilled(EnemyActor* enemy)
{
	mKills++;
	int room = enemy->GetRoom();
	if (room >= 0 && room < static_cast<int>(mRoomAlive.size()))
	{
		mRoomAlive[room]--;
		if (mRoomAlive[room] == 0 && mKills < mTotalEnemies)
		{
			// Reward clearing a room
			std::string msg = mLevel->GetRooms()[room].mName + " " +
				GetText("RoomCleared");
			mHUD->ShowMessage(msg, Vector3(0.4f, 1.0f, 0.5f), 3.0f);
			if (mPlayer)
			{
				mPlayer->Heal(25);
			}
		}
	}

	if (mKills >= mTotalEnemies && !mMissionOver)
	{
		mMissionOver = true;
		mVictory = true;
		mEndTimer = 1.5f;
		mHUD->ShowMessage(GetText("AllClear"), Vector3(0.4f, 1.0f, 0.5f), 3.0f);
		if (mPlayer)
		{
			mPlayer->SetControlEnabled(false);
		}
	}
}

void Game::OnPlayerDied()
{
	if (mMissionOver)
	{
		return;
	}
	mMissionOver = true;
	mVictory = false;
	mEndTimer = 1.2f;
	mHUD->ShowMessage(GetText("YouDied"), Vector3(1.0f, 0.2f, 0.2f), 3.0f);
	// Drop into third person to see what happened
	if (mPlayer)
	{
		mPlayer->GetCamera()->SetMode(PlayerCamera::EThirdPerson);
	}
}

void Game::UnloadData()
{
	// Delete actors
	// Because ~Actor calls RemoveActor, have to use a different style loop
	while (!mActors.empty())
	{
		delete mActors.back();
	}

	// Clear the UI stack
	while (!mUIStack.empty())
	{
		delete mUIStack.back();
		mUIStack.pop_back();
	}

	if (mRenderer)
	{
		mRenderer->UnloadData();
	}

	// Unload fonts
	for (auto f : mFonts)
	{
		f.second->Unload();
		delete f.second;
	}

	// Unload skeletons
	for (auto s : mSkeletons)
	{
		delete s.second;
	}

	// Unload animations
	for (auto a : mAnims)
	{
		delete a.second;
	}

	delete mLevel;
	mLevel = nullptr;
}

void Game::Shutdown()
{
	UnloadData();
	TTF_Quit();
	delete mPhysWorld;
	if (mRenderer)
	{
		mRenderer->Shutdown();
	}
	if (mAudioSystem)
	{
		mAudioSystem->Shutdown();
	}
	SDL_Quit();
}

void Game::AddActor(Actor* actor)
{
	// If we're updating actors, need to add to pending
	if (mUpdatingActors)
	{
		mPendingActors.emplace_back(actor);
	}
	else
	{
		mActors.emplace_back(actor);
	}
}

void Game::RemoveActor(Actor* actor)
{
	// Is it in pending actors?
	auto iter = std::find(mPendingActors.begin(), mPendingActors.end(), actor);
	if (iter != mPendingActors.end())
	{
		// Swap to end of vector and pop off (avoid erase copies)
		std::iter_swap(iter, mPendingActors.end() - 1);
		mPendingActors.pop_back();
	}

	// Is it in actors?
	iter = std::find(mActors.begin(), mActors.end(), actor);
	if (iter != mActors.end())
	{
		// Swap to end of vector and pop off (avoid erase copies)
		std::iter_swap(iter, mActors.end() - 1);
		mActors.pop_back();
	}
}

void Game::PushUI(UIScreen* screen)
{
	mUIStack.emplace_back(screen);
}

Font* Game::GetFont(const std::string& fileName)
{
	auto iter = mFonts.find(fileName);
	if (iter != mFonts.end())
	{
		return iter->second;
	}
	else
	{
		Font* font = new Font(this);
		if (font->Load(fileName))
		{
			mFonts.emplace(fileName, font);
		}
		else
		{
			font->Unload();
			delete font;
			font = nullptr;
		}
		return font;
	}
}


void Game::LoadText(const std::string& fileName)
{
	// Clear the existing map, if already loaded
	mText.clear();
	// Try to open the file
	std::ifstream file(fileName);
	if (!file.is_open())
	{
		SDL_Log("Text file %s not found", fileName.c_str());
		return;
	}
	// Read the entire file to a string stream
	std::stringstream fileStream;
	fileStream << file.rdbuf();
	std::string contents = fileStream.str();
	// Open this file in rapidJSON
	rapidjson::StringStream jsonStr(contents.c_str());
	rapidjson::Document doc;
	doc.ParseStream(jsonStr);
	if (!doc.IsObject())
	{
		SDL_Log("Text file %s is not valid JSON", fileName.c_str());
		return;
	}
	// Parse the text map
	const rapidjson::Value& actions = doc["TextMap"];
	for (rapidjson::Value::ConstMemberIterator itr = actions.MemberBegin();
		itr != actions.MemberEnd(); ++itr)
	{
		if (itr->name.IsString() && itr->value.IsString())
		{
			mText.emplace(itr->name.GetString(), 
				itr->value.GetString());
		}
	}
}

const std::string& Game::GetText(const std::string& key)
{
	static std::string errorMsg("**KEY NOT FOUND**");
	// Find this text in the map, if it exists
	auto iter = mText.find(key);
	if (iter != mText.end())
	{
		return iter->second;
	}
	else
	{
		return errorMsg;
	}
}

Skeleton* Game::GetSkeleton(const std::string& fileName)
{
	auto iter = mSkeletons.find(fileName);
	if (iter != mSkeletons.end())
	{
		return iter->second;
	}
	else
	{
		Skeleton* sk = new Skeleton();
		if (sk->Load(fileName))
		{
			mSkeletons.emplace(fileName, sk);
		}
		else
		{
			delete sk;
			sk = nullptr;
		}
		return sk;
	}
}

Animation* Game::GetAnimation(const std::string& fileName)
{
	auto iter = mAnims.find(fileName);
	if (iter != mAnims.end())
	{
		return iter->second;
	}
	else
	{
		Animation* anim = new Animation();
		if (anim->Load(fileName))
		{
			mAnims.emplace(fileName, anim);
		}
		else
		{
			delete anim;
			anim = nullptr;
		}
		return anim;
	}
}
