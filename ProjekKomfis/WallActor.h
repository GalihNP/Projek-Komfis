#pragma once
#include "Actor.h"

class WallActor : public Actor
{
public:
	WallActor(class Game* game, const Vector3& tint);
	~WallActor();
	class BoxComponent* GetBox() { return mBox; }
private:
	class BoxComponent* mBox;
};
