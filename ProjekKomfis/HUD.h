#pragma once
#include "UIScreen.h"
#include <vector>
#include <string>

class HUD : public UIScreen
{
public:
	HUD(class Game* game);
	~HUD();

	void Update(float deltaTime) override;
	void Draw(class Shader* shader) override;

	void AddTargetComponent(class TargetComponent* tc);
	void RemoveTargetComponent(class TargetComponent* tc);

	void ShowMessage(const std::string& text, const Vector3& color,
		float duration = 3.0f);
	void OnLevelStart();
protected:
	void UpdateCrosshair(float deltaTime);
	void UpdateRadar(float deltaTime);
	void UpdateTexts();

	struct TextLine
	{
		std::string mText;
		Vector3 mColor;
		int mSize = 0;
		class Texture* mTexture = nullptr;
	};
	void SetLine(TextLine& line, const std::string& text,
		const Vector3& color, int size);
	void DrawLine(class Shader* shader, TextLine& line,
		const Vector2& pos, int align = 0);
	void FreeLine(TextLine& line);

	class Texture* mHealthBar;
	class Texture* mRadar;
	class Texture* mCrosshair;
	class Texture* mCrosshairEnemy;
	class Texture* mBlipTex;
	class Texture* mRadarArrow;

	std::vector<class TargetComponent*> mTargetComps;
	std::vector<Vector2> mBlips;
	float mRadarRange;
	float mRadarRadius;
	bool mTargetEnemy;

	TextLine mHealthText;
	TextLine mObjectiveText;
	TextLine mRoomText;
	TextLine mModeText;
	TextLine mHelpText;
	TextLine mMessageText;
	float mMessageTimer;
	float mHelpTimer;
};
