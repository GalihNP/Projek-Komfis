// ----------------------------------------------------------------
// From Game Programming in C++ by Sanjay Madhav
// Copyright (C) 2017 Sanjay Madhav. All rights reserved.
//
// Released under the BSD License
// See LICENSE in root directory for full details.
// ----------------------------------------------------------------

#pragma once
#include "UIScreen.h"
#include <vector>
#include <string>

class HUD : public UIScreen
{
public:
	// (Lower draw order corresponds with further back)
	HUD(class Game* game);
	~HUD();

	void Update(float deltaTime) override;
	void Draw(class Shader* shader) override;

	void AddTargetComponent(class TargetComponent* tc);
	void RemoveTargetComponent(class TargetComponent* tc);

	// Big centered message shown for a few seconds
	void ShowMessage(const std::string& text, const Vector3& color,
		float duration = 3.0f);
	// Reset per-mission HUD state
	void OnLevelStart();
protected:
	void UpdateCrosshair(float deltaTime);
	void UpdateRadar(float deltaTime);
	void UpdateTexts();

	// A line of text that is only re-rendered when it changes
	struct TextLine
	{
		std::string mText;
		Vector3 mColor;
		int mSize = 0;
		class Texture* mTexture = nullptr;
	};
	void SetLine(TextLine& line, const std::string& text,
		const Vector3& color, int size);
	// align: -1 = left edge at x, 0 = centered, 1 = right edge at x
	void DrawLine(class Shader* shader, TextLine& line,
		const Vector2& pos, int align = 0);
	void FreeLine(TextLine& line);

	class Texture* mHealthBar;
	class Texture* mRadar;
	class Texture* mCrosshair;
	class Texture* mCrosshairEnemy;
	class Texture* mBlipTex;
	class Texture* mRadarArrow;

	// All the target components in the game
	std::vector<class TargetComponent*> mTargetComps;
	// 2D offsets of blips relative to radar
	std::vector<Vector2> mBlips;
	// Adjust range of radar and radius
	float mRadarRange;
	float mRadarRadius;
	// Whether the crosshair targets an enemy
	bool mTargetEnemy;

	// Text
	TextLine mHealthText;
	TextLine mObjectiveText;
	TextLine mRoomText;
	TextLine mModeText;
	TextLine mHelpText;
	TextLine mMessageText;
	float mMessageTimer;
	float mHelpTimer;
};
