// ----------------------------------------------------------------
// Shown when the mission ends (all enemies dead, or player dead)
// ----------------------------------------------------------------

#pragma once
#include "UIScreen.h"

class GameOverScreen : public UIScreen
{
public:
	GameOverScreen(class Game* game, bool victory);
	~GameOverScreen();

	void Draw(class Shader* shader) override;
	void HandleKeyPress(int key) override;
private:
	class Texture* mStats;
};
