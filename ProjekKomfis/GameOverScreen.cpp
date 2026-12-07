// ----------------------------------------------------------------
// Mission complete / mission failed screen
// ----------------------------------------------------------------

#include "GameOverScreen.h"
#include "Game.h"
#include "Renderer.h"
#include "Font.h"
#include "Texture.h"
#include <SDL/SDL.h>
#include <cstdio>

GameOverScreen::GameOverScreen(Game* game, bool victory)
	:UIScreen(game)
	,mStats(nullptr)
{
	mGame->SetState(Game::EPaused);
	SetRelativeMouseMode(false);

	mBackground = mGame->GetRenderer()->GetTexture("Assets/DialogBG.png");
	mBGPos = Vector2(0.0f, 0.0f);
	mTitlePos = Vector2(0.0f, 95.0f);
	mNextButtonPos = Vector2(0.0f, -15.0f);

	if (victory)
	{
		SetTitle("VictoryTitle", Vector3(0.05f, 0.45f, 0.1f), 40);
	}
	else
	{
		SetTitle("DefeatTitle", Vector3(0.6f, 0.05f, 0.05f), 40);
	}

	// "Time 02:15   Kills 7 / 15"
	int seconds = static_cast<int>(mGame->GetMissionTime());
	char buf[128];
	snprintf(buf, sizeof(buf), "%s %02d:%02d     %s %d / %d",
		mGame->GetText("TimeLabel").c_str(), seconds / 60, seconds % 60,
		mGame->GetText("KillsLabel").c_str(),
		mGame->GetKills(), mGame->GetTotalEnemies());
	mStats = mFont->RenderString(buf, Vector3(0.1f, 0.1f, 0.1f), 24);

	AddButton("RestartButton", [this]() {
		mGame->RequestRestart();
		Close();
	});
	AddButton("QuitButton", [this]() {
		mGame->SetState(Game::EQuit);
	});
}

GameOverScreen::~GameOverScreen()
{
	if (mStats)
	{
		mStats->Unload();
		delete mStats;
	}
	SetRelativeMouseMode(true);
	if (mGame->GetState() != Game::EQuit)
	{
		mGame->SetState(Game::EGameplay);
	}
}

void GameOverScreen::Draw(Shader* shader)
{
	UIScreen::Draw(shader);
	if (mStats)
	{
		DrawTexture(shader, mStats, Vector2(0.0f, 45.0f));
	}
}

void GameOverScreen::HandleKeyPress(int key)
{
	UIScreen::HandleKeyPress(key);
	if (key == SDLK_r || key == SDLK_RETURN)
	{
		mGame->RequestRestart();
		Close();
	}
}
