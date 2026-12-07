// ----------------------------------------------------------------
// One solid 250x250x250 block of level wall (cube mesh + collision)
// ----------------------------------------------------------------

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
