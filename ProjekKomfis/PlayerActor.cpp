// ----------------------------------------------------------------
// The player character
// ----------------------------------------------------------------

#include "PlayerActor.h"
#include <SDL/SDL.h>
#include "Game.h"
#include "Renderer.h"
#include "PhysWorld.h"
#include "SkeletalMeshComponent.h"
#include "MeshComponent.h"
#include "BoxComponent.h"
#include "AudioComponent.h"
#include "AudioSystem.h"
#include "PlayerCamera.h"
#include "ProjectileActor.h"
#include "WallActor.h"
#include "Level.h"

namespace
{
	const float cMouseSensitivity = 0.0025f; // radians per mouse pixel
	const float cRunSpeed = 450.0f;
	const float cSprintSpeed = 700.0f;
	const float cJumpSpeed = 520.0f;
	const float cGravity = 1400.0f;
	const float cFireInterval = 0.16f;
	const int cBulletDamage = 34;          // 3 hits per enemy
	// First-person rifle placement relative to the camera
	const float cRifleForward = 30.0f;
	const float cRifleRight = 16.0f;
	const float cRifleDown = 20.0f;
}

PlayerActor::PlayerActor(Game* game)
	:Actor(game)
	,mMoveInput(Vector3::Zero)
	,mSprint(false)
	,mWantFire(false)
	,mControlEnabled(true)
	,mYaw(0.0f)
	,mVertSpeed(0.0f)
	,mOnGround(true)
	,mFireCooldown(0.0f)
	,mHealth(100)
	,mHurtTimer(0.0f)
	,mAnimState(EAnimNone)
{
	mMeshComp = new SkeletalMeshComponent(this);
	mMeshComp->SetMesh(game->GetRenderer()->GetMesh("Assets/CatWarrior.gpmesh"));
	mMeshComp->SetSkeleton(game->GetSkeleton("Assets/CatWarrior.gpskel"));
	UpdateAnimation(false);

	// Collision box around the body (not the mesh bounds, which
	// include the outstretched arms of the bind pose)
	mBox = new BoxComponent(this);
	mBox->SetObjectBox(AABB(Vector3(-45.0f, -45.0f, 0.0f),
		Vector3(45.0f, 45.0f, 215.0f)));
	mBox->SetShouldRotate(false);

	mAudioComp = new AudioComponent(this);
	mCamera = new PlayerCamera(this);

	// Rifle shown only in first person
	mRifle = new Actor(game);
	mRifleMesh = new MeshComponent(mRifle);
	mRifleMesh->SetMesh(game->GetRenderer()->GetMesh("Assets/Rifle.gpmesh"));
	mRifleMesh->SetVisible(false);
}

void PlayerActor::SetYaw(float yaw)
{
	mYaw = yaw;
	SetRotation(Quaternion(Vector3::UnitZ, mYaw));
}

void PlayerActor::ToggleCameraMode()
{
	mCamera->ToggleMode();
}

void PlayerActor::ActorInput(const uint8_t* keys)
{
	int x = 0, y = 0;
	Uint32 buttons = SDL_GetRelativeMouseState(&x, &y);
	if (!mControlEnabled)
	{
		mMoveInput = Vector3::Zero;
		mWantFire = false;
		return;
	}

	// Mouse: horizontal turns the character, vertical tilts the camera
	SetYaw(mYaw + x * cMouseSensitivity);
	mCamera->AddPitch(-y * cMouseSensitivity);

	// WASD relative to where we're facing
	mMoveInput = Vector3::Zero;
	if (keys[SDL_SCANCODE_W]) { mMoveInput.x += 1.0f; }
	if (keys[SDL_SCANCODE_S]) { mMoveInput.x -= 1.0f; }
	if (keys[SDL_SCANCODE_D]) { mMoveInput.y += 1.0f; }
	if (keys[SDL_SCANCODE_A]) { mMoveInput.y -= 1.0f; }
	mSprint = keys[SDL_SCANCODE_LSHIFT] || keys[SDL_SCANCODE_RSHIFT];

	if (keys[SDL_SCANCODE_SPACE] && mOnGround)
	{
		mVertSpeed = cJumpSpeed;
		mOnGround = false;
	}

	mWantFire = (buttons & SDL_BUTTON(SDL_BUTTON_LEFT)) != 0;
}

void PlayerActor::UpdateActor(float deltaTime)
{
	Actor::UpdateActor(deltaTime);
	mFireCooldown -= deltaTime;
	mHurtTimer -= deltaTime;

	// Horizontal movement
	Vector3 pos = GetPosition();
	Vector3 move = GetForward() * mMoveInput.x + GetRight() * mMoveInput.y;
	bool moving = move.LengthSq() > 0.01f;
	if (moving)
	{
		move.Normalize();
		float speed = mSprint ? cSprintSpeed : cRunSpeed;
		pos += move * speed * deltaTime;
	}

	// Jumping / gravity
	mVertSpeed -= cGravity * deltaTime;
	pos.z += mVertSpeed * deltaTime;
	if (pos.z <= kFloorZ)
	{
		pos.z = kFloorZ;
		mVertSpeed = 0.0f;
		mOnGround = true;
	}
	SetPosition(pos);

	// Slide along walls
	GetGame()->ResolveWallCollisions(this, mBox);

	UpdateAnimation(moving);

	// Camera follows after we've moved
	mCamera->UpdateView(deltaTime);
	mMeshComp->SetVisible(!mCamera->IsTooCloseToOwner());
	UpdateRifle();
	UpdateShotSounds();

	// Hurt flash on the character model
	mMeshComp->SetEmissive(mHurtTimer > 0.0f ?
		Vector3(0.5f, 0.05f, 0.05f) : Vector3::Zero);

	if (mWantFire && mControlEnabled && mFireCooldown <= 0.0f)
	{
		Fire();
	}
}

void PlayerActor::UpdateAnimation(bool moving)
{
	AnimState want = !moving ? EAnimIdle : (mSprint ? EAnimSprint : EAnimRun);
	if (want == mAnimState)
	{
		return;
	}
	mAnimState = want;
	Game* game = GetGame();
	switch (want)
	{
	case EAnimIdle:
		mMeshComp->PlayAnimation(game->GetAnimation("Assets/CatActionIdle.gpanim"));
		break;
	case EAnimRun:
		mMeshComp->PlayAnimation(game->GetAnimation("Assets/CatRunSprint.gpanim"), 1.1f);
		break;
	case EAnimSprint:
		mMeshComp->PlayAnimation(game->GetAnimation("Assets/CatRunSprint.gpanim"), 1.6f);
		break;
	default:
		break;
	}
}

void PlayerActor::UpdateRifle()
{
	Vector3 forward = mCamera->GetViewForward();
	Vector3 up = mCamera->GetViewUp();
	Vector3 pos = mCamera->GetCameraPos() + forward * cRifleForward +
		GetRight() * cRifleRight - up * cRifleDown;
	mRifle->SetPosition(pos);
	// Pitch about local Y (negative = nose up), then yaw about Z
	Quaternion q = Quaternion::Concatenate(
		Quaternion(Vector3::UnitY, -mCamera->GetPitch()),
		Quaternion(Vector3::UnitZ, mYaw));
	mRifle->SetRotation(q);
	mRifleMesh->SetVisible(mCamera->IsInsideHead());
}

Vector3 PlayerActor::GetMuzzlePos() const
{
	if (mCamera->IsInsideHead())
	{
		// Tip of the first-person rifle
		Vector3 forward = mCamera->GetViewForward();
		Vector3 up = mCamera->GetViewUp();
		return mCamera->GetCameraPos() + forward * (cRifleForward + 60.0f) +
			GetRight() * cRifleRight - up * (cRifleDown - 6.0f);
	}
	// Third person: from the character's right hand area
	return GetPosition() + Vector3::UnitZ * 140.0f +
		GetForward() * 55.0f + GetRight() * 30.0f;
}

void PlayerActor::Fire()
{
	mFireCooldown = cFireInterval;
	Game* game = GetGame();
	PhysWorld* phys = game->GetPhysWorld();

	// What's under the crosshair? (ray from the camera through screen center)
	Vector3 start, dir;
	game->GetRenderer()->GetScreenDirection(start, dir);
	Vector3 aim = start + dir * 8000.0f;
	PhysWorld::CollisionInfo info;
	if (phys->SegmentCast(LineSegment(start, aim), info, this))
	{
		aim = info.mPoint;
	}

	// Shoot from the gun towards that point
	Vector3 muzzle = GetMuzzlePos();
	// If the muzzle is poking through a wall, fire from the chest instead
	Vector3 chest = GetPosition() + Vector3::UnitZ * 140.0f;
	if (phys->SegmentCastFiltered(LineSegment(chest, muzzle), info,
		[](Actor* a) { return dynamic_cast<WallActor*>(a) != nullptr; }))
	{
		muzzle = chest;
	}
	Vector3 shotDir = aim - muzzle;
	if (shotDir.LengthSq() < 60.0f * 60.0f)
	{
		shotDir = dir;
	}
	shotDir.Normalize();

	new ProjectileActor(game, this, true, muzzle, shotDir, cBulletDamage);
	// Play the shot at the camera (listener) position. The camera is far from
	// the player's feet (first and third person), so a 3D event placed on the
	// actor could be attenuated to silence.
	SoundEvent shotSound = game->GetAudioSystem()->PlayEvent("event:/Shot");
	if (shotSound.Is3D())
	{
		shotSound.Set3DAttributes(Matrix4::CreateTranslation(mCamera->GetCameraPos()));
		// Keep following the camera until the sound finishes
		mShotSounds.push_back(shotSound);
	}
}

void PlayerActor::UpdateShotSounds()
{
	Matrix4 listenerPos = Matrix4::CreateTranslation(mCamera->GetCameraPos());
	auto iter = mShotSounds.begin();
	while (iter != mShotSounds.end())
	{
		if (iter->IsValid())
		{
			iter->Set3DAttributes(listenerPos);
			++iter;
		}
		else
		{
			iter = mShotSounds.erase(iter);
		}
	}
}

void PlayerActor::TakeDamage(int amount)
{
	if (IsDead())
	{
		return;
	}
	mHealth = Math::Max(0, mHealth - amount);
	mHurtTimer = 0.35f;
	if (IsDead())
	{
		mControlEnabled = false;
		GetGame()->OnPlayerDied();
	}
}

void PlayerActor::Heal(int amount)
{
	if (!IsDead())
	{
		mHealth = Math::Min(GetMaxHealth(), mHealth + amount);
	}
}
