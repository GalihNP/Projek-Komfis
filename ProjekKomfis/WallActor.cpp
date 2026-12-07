// ----------------------------------------------------------------
// One solid block of level wall
// ----------------------------------------------------------------

#include "WallActor.h"
#include "Game.h"
#include "Renderer.h"
#include "MeshComponent.h"
#include "BoxComponent.h"
#include "Mesh.h"
#include "Level.h"

WallActor::WallActor(Game* game, const Vector3& tint)
	:Actor(game)
{
	// Block mesh is 1x1x1, so a uniform scale gives one full map cell
	SetScale(kCellSize);
	MeshComponent* mc = new MeshComponent(this);
	Mesh* mesh = game->GetRenderer()->GetMesh("Assets/WallBlock.gpmesh");
	mc->SetMesh(mesh);
	mc->SetTint(tint);

	mBox = new BoxComponent(this);
	mBox->SetObjectBox(mesh->GetBox());
	mBox->SetShouldRotate(false);

	game->AddWall(this);
}

WallActor::~WallActor()
{
	GetGame()->RemoveWall(this);
}
