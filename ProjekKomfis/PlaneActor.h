#pragma once
#include "Actor.h"

class PlaneActor : public Actor
{
public:
	PlaneActor(class Game* game);
	~PlaneActor();
	class BoxComponent* GetBox() { return mBox; }
	class MeshComponent* GetMeshComp() { return mMeshComp; }
private:
	class MeshComponent* mMeshComp;
	class BoxComponent* mBox;
};
