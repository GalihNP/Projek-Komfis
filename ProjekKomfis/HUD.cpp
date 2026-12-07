// ----------------------------------------------------------------
// From Game Programming in C++ by Sanjay Madhav
// Copyright (C) 2017 Sanjay Madhav. All rights reserved.
//
// Released under the BSD License
// See LICENSE in root directory for full details.
// ----------------------------------------------------------------

#include "HUD.h"
#include "Texture.h"
#include "Shader.h"
#include "Game.h"
#include "Renderer.h"
#include "PhysWorld.h"
#include "PlayerActor.h"
#include "PlayerCamera.h"
#include "Font.h"
#include "Level.h"
#include <algorithm>
#include <cstdio>
#include "TargetComponent.h"

HUD::HUD(Game* game)
	:UIScreen(game)
	,mRadarRange(2500.0f)
	,mRadarRadius(92.0f)
	,mTargetEnemy(false)
	,mMessageTimer(0.0f)
	,mHelpTimer(0.0f)
{
	Renderer* r = mGame->GetRenderer();
	mHealthBar = r->GetTexture("Assets/HealthBar.png");
	mRadar = r->GetTexture("Assets/Radar.png");
	mCrosshair = r->GetTexture("Assets/Crosshair.png");
	mCrosshairEnemy = r->GetTexture("Assets/CrosshairRed.png");
	mBlipTex = r->GetTexture("Assets/Blip.png");
	mRadarArrow = r->GetTexture("Assets/RadarArrow.png");
}

HUD::~HUD()
{
	FreeLine(mHealthText);
	FreeLine(mObjectiveText);
	FreeLine(mRoomText);
	FreeLine(mModeText);
	FreeLine(mHelpText);
	FreeLine(mMessageText);
}

void HUD::Update(float deltaTime)
{
	UIScreen::Update(deltaTime);

	if (!mGame->GetPlayer())
	{
		return;
	}
	// Messages only count down while actually playing
	if (mGame->GetState() == Game::EGameplay)
	{
		mMessageTimer -= deltaTime;
		mHelpTimer -= deltaTime;
	}
	UpdateCrosshair(deltaTime);
	UpdateRadar(deltaTime);
	UpdateTexts();
}

void HUD::Draw(Shader* shader)
{
	if (!mGame->GetPlayer())
	{
		return;
	}

	// Menus (pause / mission over) draw on top, so keep the HUD minimal then
	const bool playing = mGame->GetState() == Game::EGameplay;

	// Crosshair (red when over an enemy)
	if (playing)
	{
		Texture* cross = mTargetEnemy ? mCrosshairEnemy : mCrosshair;
		DrawTexture(shader, cross, Vector2::Zero, 2.0f);
	}

	// Radar
	const Vector2 cRadarPos(-390.0f, 275.0f);
	DrawTexture(shader, mRadar, cRadarPos, 1.0f);
	// Blips
	for (Vector2& blip : mBlips)
	{
		DrawTexture(shader, mBlipTex, cRadarPos + blip, 1.0f);
	}
	// Radar arrow
	DrawTexture(shader, mRadarArrow, cRadarPos);

	// Text
	const float halfW = mGame->GetRenderer()->GetScreenWidth() * 0.5f;
	const float halfH = mGame->GetRenderer()->GetScreenHeight() * 0.5f;
	DrawLine(shader, mHealthText, Vector2(-halfW + 24.0f, -halfH + 34.0f), -1);
	if (!playing)
	{
		return;
	}
	DrawLine(shader, mObjectiveText, Vector2(0.0f, halfH - 30.0f));
	DrawLine(shader, mRoomText, Vector2(0.0f, halfH - 62.0f));
	DrawLine(shader, mModeText, Vector2(halfW - 24.0f, -halfH + 28.0f), 1);
	if (mHelpTimer > 0.0f)
	{
		DrawLine(shader, mHelpText, Vector2(0.0f, -halfH + 80.0f));
	}
	if (mMessageTimer > 0.0f)
	{
		DrawLine(shader, mMessageText, Vector2(0.0f, 150.0f));
	}
}

void HUD::OnLevelStart()
{
	mHelpTimer = 15.0f;
	std::string objective = mGame->GetText("Objective");
	size_t pos = objective.find("{0}");
	if (pos != std::string::npos)
	{
		objective.replace(pos, 3, std::to_string(mGame->GetTotalEnemies()));
	}
	ShowMessage(objective, Vector3(1.0f, 0.85f, 0.3f), 5.0f);
}

void HUD::ShowMessage(const std::string& text, const Vector3& color, float duration)
{
	SetLine(mMessageText, text, color, 34);
	mMessageTimer = duration;
}

void HUD::UpdateTexts()
{
	PlayerActor* player = mGame->GetPlayer();
	char buf[128];

	// Health (turns red when low or just hit)
	int hp = player->GetHealth();
	Vector3 hpColor = Color::White;
	if (player->GetHurtTimer() > 0.0f || hp <= 30)
	{
		hpColor = Vector3(1.0f, 0.25f, 0.2f);
	}
	snprintf(buf, sizeof(buf), "%s %d", mGame->GetText("HealthLabel").c_str(), hp);
	SetLine(mHealthText, buf, hpColor, 40);

	// Objective counter
	int left = mGame->GetTotalEnemies() - mGame->GetKills();
	snprintf(buf, sizeof(buf), "%s  %d / %d",
		mGame->GetText("EnemiesLeft").c_str(), left, mGame->GetTotalEnemies());
	SetLine(mObjectiveText, buf, left == 0 ? Vector3(0.4f, 1.0f, 0.4f) : Color::White, 28);

	// Which room we're in
	Level* level = mGame->GetLevel();
	int room = level->GetRoomAt(player->GetPosition());
	std::string roomName = (room >= 0) ?
		level->GetRooms()[room].mName : mGame->GetText("Corridor");
	SetLine(mRoomText, roomName, Vector3(0.75f, 0.8f, 0.85f), 22);

	// Camera mode
	bool fps = player->GetCamera()->GetMode() == PlayerCamera::EFirstPerson;
	SetLine(mModeText, mGame->GetText(fps ? "ModeFPS" : "ModeTPS"),
		Vector3(0.85f, 0.85f, 0.85f), 20);

	SetLine(mHelpText, mGame->GetText("Controls"), Vector3(0.85f, 0.85f, 0.85f), 18);
}

void HUD::SetLine(TextLine& line, const std::string& text,
	const Vector3& color, int size)
{
	if (line.mTexture && line.mText == text && line.mSize == size &&
		(line.mColor - color).LengthSq() < 0.0001f)
	{
		return;
	}
	FreeLine(line);
	line.mText = text;
	line.mColor = color;
	line.mSize = size;
	if (!text.empty())
	{
		line.mTexture = mFont->RenderString(text, color, size);
	}
}

void HUD::DrawLine(Shader* shader, TextLine& line, const Vector2& pos, int align)
{
	if (!line.mTexture)
	{
		return;
	}
	Vector2 p = pos;
	float halfWidth = line.mTexture->GetWidth() * 0.5f;
	if (align < 0)
	{
		p.x += halfWidth;
	}
	else if (align > 0)
	{
		p.x -= halfWidth;
	}
	DrawTexture(shader, line.mTexture, p);
}

void HUD::FreeLine(TextLine& line)
{
	if (line.mTexture)
	{
		line.mTexture->Unload();
		delete line.mTexture;
		line.mTexture = nullptr;
	}
	line.mText.clear();
}

void HUD::AddTargetComponent(TargetComponent* tc)
{
	mTargetComps.emplace_back(tc);
}

void HUD::RemoveTargetComponent(TargetComponent* tc)
{
	auto iter = std::find(mTargetComps.begin(), mTargetComps.end(),
		tc);
	if (iter != mTargetComps.end())
	{
		mTargetComps.erase(iter);
	}
}

void HUD::UpdateCrosshair(float deltaTime)
{
	// Reset to regular cursor
	mTargetEnemy = false;
	// Make a line segment
	const float cAimDist = 5000.0f;
	Vector3 start, dir;
	mGame->GetRenderer()->GetScreenDirection(start, dir);
	LineSegment l(start, start + dir * cAimDist);
	// Segment cast (ignore the player, who may be in front of a TPS camera)
	PhysWorld::CollisionInfo info;
	if (mGame->GetPhysWorld()->SegmentCast(l, info, mGame->GetPlayer()))
	{
		// Is this a target?
		for (auto tc : mTargetComps)
		{
			if (tc->GetOwner() == info.mActor)
			{
				mTargetEnemy = true;
				break;
			}
		}
	}
}

void HUD::UpdateRadar(float deltaTime)
{
	// Clear blip positions from last frame
	mBlips.clear();

	// Convert player position to radar coordinates (x forward, z up)
	Vector3 playerPos = mGame->GetPlayer()->GetPosition();
	Vector2 playerPos2D(playerPos.y, playerPos.x);
	// Ditto for player forward
	Vector3 playerForward = mGame->GetPlayer()->GetForward();
	Vector2 playerForward2D(playerForward.x, playerForward.y);

	// Use atan2 to get rotation of radar
	float angle = Math::Atan2(playerForward2D.y, playerForward2D.x);
	// Make a 2D rotation matrix
	Matrix3 rotMat = Matrix3::CreateRotation(angle);

	// Get positions of blips
	for (auto tc : mTargetComps)
	{
		Vector3 targetPos = tc->GetOwner()->GetPosition();
		Vector2 actorPos2D(targetPos.y, targetPos.x);

		// Calculate vector between player and target
		Vector2 playerToTarget = actorPos2D - playerPos2D;

		// See if within range
		if (playerToTarget.LengthSq() <= (mRadarRange * mRadarRange))
		{
			// Convert playerToTarget into an offset from
			// the center of the on-screen radar
			Vector2 blipPos = playerToTarget;
			blipPos *= mRadarRadius/mRadarRange;

			// Rotate blipPos
			blipPos = Vector2::Transform(blipPos, rotMat);
			mBlips.emplace_back(blipPos);
		}
	}
}
