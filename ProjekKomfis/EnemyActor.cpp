// ----------------------------------------------------------------
// Enemy AI
// ----------------------------------------------------------------

#include "EnemyActor.h"
#include "Game.h"
#include "Renderer.h"
#include "PhysWorld.h"
#include "AudioSystem.h"
#include "SkeletalMeshComponent.h"
#include "BoxComponent.h"
#include "AudioComponent.h"
#include "TargetComponent.h"
#include "PlayerActor.h"
#include "PlayerCamera.h"
#include "ProjectileActor.h"
#include "Level.h"
#include <random>

namespace
{
	const int cMaxHealth = 100;
	const int cBulletDamage = 8;
	const float cSightRange = 2600.0f;
	const float cWalkSpeed = 170.0f;
	const float cChaseSpeed = 330.0f;
	const float cTurnSpeed = 6.0f;          // radians per second
	const float cPreferredRange = 650.0f;   // stop approaching at this distance
	const float cHuntMemory = 6.0f;         // seconds to keep searching
	const Vector3 cBaseTint(1.25f, 0.45f, 0.45f);
	const Vector3 cBaseGlow(0.06f, 0.0f, 0.0f);
}

EnemyActor::EnemyActor(Game* game, int room)
	:Actor(game)
	,mState(EIdle)
	,mRoom(room)
	,mHealth(cMaxHealth)
	,mYaw(0.0f)
	,mPatrolTarget(Vector3::Zero)
	,mLastSeenPos(Vector3::Zero)
	,mStateTimer(0.0f)
	,mSightTimer(0.0f)
	,mFireTimer(0.0f)
	,mHuntTimer(0.0f)
	,mFlashTimer(0.0f)
	,mSeesPlayer(false)
	,mRunning(false)
	,mAnimSet(false)
{
	mMeshComp = new SkeletalMeshComponent(this);
	mMeshComp->SetMesh(game->GetRenderer()->GetMesh("Assets/CatWarrior.gpmesh"));
	mMeshComp->SetSkeleton(game->GetSkeleton("Assets/CatWarrior.gpskel"));
	mMeshComp->SetTint(cBaseTint);
	mMeshComp->SetEmissive(cBaseGlow);
	SetRunning(false);

	mBox = new BoxComponent(this);
	mBox->SetObjectBox(AABB(Vector3(-45.0f, -45.0f, 0.0f),
		Vector3(45.0f, 45.0f, 215.0f)));
	mBox->SetShouldRotate(false);

	mAudioComp = new AudioComponent(this);
	// Shows up on the radar and turns the crosshair red
	new TargetComponent(this);

	mStateTimer = RandomRange(0.5f, 3.0f);
	mSightTimer = RandomRange(0.0f, 0.2f);
	game->AddEnemy(this);
}

EnemyActor::~EnemyActor()
{
	GetGame()->RemoveEnemy(this);
}

float EnemyActor::RandomRange(float min, float max)
{
	std::uniform_real_distribution<float> dist(min, max);
	return dist(GetGame()->GetRandom());
}

void EnemyActor::SetYaw(float yaw)
{
	mYaw = yaw;
	SetRotation(Quaternion(Vector3::UnitZ, mYaw));
}

void EnemyActor::UpdateActor(float deltaTime)
{
	Actor::UpdateActor(deltaTime);
	Game* game = GetGame();
	PlayerActor* player = game->GetPlayer();

	// Hit flash
	mFlashTimer -= deltaTime;
	mMeshComp->SetEmissive(mFlashTimer > 0.0f ?
		Vector3(0.7f, 0.7f, 0.7f) : cBaseGlow);

	// Look for the player a few times per second (raycasts aren't free)
	mSightTimer -= deltaTime;
	if (mSightTimer <= 0.0f)
	{
		mSightTimer = 0.2f;
		mSeesPlayer = player && !player->IsDead() && CanSeePlayer();
		if (mSeesPlayer)
		{
			if (mState != EHunt)
			{
				// Reaction time before the first shot
				mFireTimer = RandomRange(0.5f, 1.0f);
				// Wake up the rest of the room too
				game->AlertRoom(mRoom, player->GetPosition());
			}
			Alert(player->GetPosition());
		}
	}

	bool moved = false;
	switch (mState)
	{
	case EIdle:
		mStateTimer -= deltaTime;
		if (mStateTimer <= 0.0f &&
			game->GetLevel()->RandomPointInRoom(mRoom, game->GetRandom(),
				true, mPatrolTarget))
		{
			mState = EPatrol;
			mStateTimer = 6.0f; // give up if stuck behind something
		}
		break;
	case EPatrol:
	{
		mStateTimer -= deltaTime;
		TurnTowards(mPatrolTarget, deltaTime);
		moved = MoveTowards(mPatrolTarget, cWalkSpeed, deltaTime);
		if (!moved || mStateTimer <= 0.0f)
		{
			mState = EIdle;
			mStateTimer = RandomRange(1.5f, 4.0f);
		}
		break;
	}
	case EHunt:
	{
		if (mSeesPlayer && player)
		{
			Vector3 target = player->GetPosition();
			TurnTowards(target, deltaTime);
			Vector3 toPlayer = target - GetPosition();
			toPlayer.z = 0.0f;
			if (toPlayer.Length() > cPreferredRange)
			{
				moved = MoveTowards(target, cChaseSpeed, deltaTime);
			}

			mFireTimer -= deltaTime;
			if (mFireTimer <= 0.0f)
			{
				toPlayer.Normalize();
				// Only shoot when roughly facing the player
				if (Vector3::Dot(toPlayer, GetForward()) > 0.9f)
				{
					FireAtPlayer();
					mFireTimer = RandomRange(1.1f, 1.9f);
				}
			}
		}
		else
		{
			// Go to where the player was last seen
			TurnTowards(mLastSeenPos, deltaTime);
			moved = MoveTowards(mLastSeenPos, cChaseSpeed, deltaTime);
			mHuntTimer -= deltaTime;
			if (mHuntTimer <= 0.0f)
			{
				mState = EIdle;
				mStateTimer = RandomRange(1.0f, 3.0f);
			}
		}
		break;
	}
	}

	KeepDistanceFromOthers();
	game->ResolveWallCollisions(this, mBox);
	SetRunning(moved);
}

bool EnemyActor::CanSeePlayer()
{
	PlayerActor* player = GetGame()->GetPlayer();
	Vector3 eye = GetPosition() + Vector3::UnitZ * 180.0f;
	Vector3 target = player->GetPosition() + Vector3::UnitZ * 120.0f;
	Vector3 toPlayer = target - eye;
	float dist = toPlayer.Length();
	if (dist > cSightRange)
	{
		return false;
	}

	// Unalerted enemies only notice what's in front of them
	// (unless the player is really close)
	if (mState != EHunt && dist > 600.0f)
	{
		Vector3 flat(toPlayer.x, toPlayer.y, 0.0f);
		flat.Normalize();
		if (Vector3::Dot(flat, GetForward()) < 0.3f)
		{
			return false;
		}
	}

	// Line of sight: first thing hit must be the player
	PhysWorld::CollisionInfo info;
	if (GetGame()->GetPhysWorld()->SegmentCast(LineSegment(eye, target), info, this))
	{
		return info.mActor == player;
	}
	return true;
}

void EnemyActor::Alert(const Vector3& lastSeenPos)
{
	if (IsDead())
	{
		return;
	}
	mState = EHunt;
	mLastSeenPos = lastSeenPos;
	mHuntTimer = cHuntMemory;
}

void EnemyActor::TurnTowards(const Vector3& point, float deltaTime)
{
	Vector3 to = point - GetPosition();
	if (to.x * to.x + to.y * to.y < 1.0f)
	{
		return;
	}
	float wanted = Math::Atan2(to.y, to.x);
	float diff = wanted - mYaw;
	// Wrap to [-pi, pi]
	while (diff > Math::Pi) { diff -= Math::TwoPi; }
	while (diff < -Math::Pi) { diff += Math::TwoPi; }
	float maxStep = cTurnSpeed * deltaTime;
	diff = Math::Clamp(diff, -maxStep, maxStep);
	SetYaw(mYaw + diff);
}

bool EnemyActor::MoveTowards(const Vector3& point, float speed, float deltaTime)
{
	Vector3 pos = GetPosition();
	Vector3 to = point - pos;
	to.z = 0.0f;
	float dist = to.Length();
	if (dist < 40.0f)
	{
		return false;
	}
	to *= 1.0f / dist;
	pos += to * Math::Min(speed * deltaTime, dist);
	SetPosition(pos);
	return true;
}

void EnemyActor::KeepDistanceFromOthers()
{
	Vector3 pos = GetPosition();
	Game* game = GetGame();
	for (EnemyActor* other : game->GetEnemies())
	{
		if (other == this || other->IsDead())
		{
			continue;
		}
		Vector3 d = pos - other->GetPosition();
		d.z = 0.0f;
		float len = d.Length();
		if (len < 150.0f && len > 0.01f)
		{
			pos += d * ((150.0f - len) / len * 0.5f);
		}
	}
	PlayerActor* player = game->GetPlayer();
	if (player)
	{
		Vector3 d = pos - player->GetPosition();
		d.z = 0.0f;
		float len = d.Length();
		if (len < 110.0f && len > 0.01f)
		{
			pos += d * ((110.0f - len) / len);
		}
	}
	SetPosition(pos);
}

void EnemyActor::FireAtPlayer()
{
	PlayerActor* player = GetGame()->GetPlayer();
	Vector3 muzzle = GetPosition() + Vector3::UnitZ * 140.0f +
		GetForward() * 60.0f + GetRight() * 25.0f;
	Vector3 target = player->GetPosition() + Vector3::UnitZ * 110.0f;
	Vector3 dir = target - muzzle;
	dir.Normalize();
	// A little inaccuracy so the player can dodge
	dir.x += RandomRange(-0.04f, 0.04f);
	dir.y += RandomRange(-0.04f, 0.04f);
	dir.z += RandomRange(-0.02f, 0.02f);
	dir.Normalize();
	new ProjectileActor(GetGame(), this, false, muzzle, dir, cBulletDamage);
	mAudioComp->PlayEvent("event:/Shot");
}

void EnemyActor::TakeDamage(int amount)
{
	if (IsDead())
	{
		return;
	}
	mHealth -= amount;
	mFlashTimer = 0.1f;
	PlayerActor* player = GetGame()->GetPlayer();
	if (player)
	{
		// Getting shot always reveals where the player is
		if (mState != EHunt)
		{
			mFireTimer = RandomRange(0.3f, 0.7f);
		}
		Alert(player->GetPosition());
	}
	if (IsDead())
	{
		Die();
	}
	else
	{
		mAudioComp->PlayEvent("event:/Ding");
	}
}

void EnemyActor::Die()
{
	Game* game = GetGame();
	DebrisActor::SpawnBurst(game, GetPosition() + Vector3::UnitZ * 110.0f,
		Vector3(1.0f, 0.25f, 0.2f), 14, 450.0f, 0.35f);
	// Death sound is the weapon (gunshot) sound. Played through the audio
	// system, not mAudioComp, because the dead actor is deleted right away
	// and its AudioComponent would cut the sound off. Placed at the listener
	// so it is always audible, same as the player's own shot.
	SoundEvent deathSound = game->GetAudioSystem()->PlayEvent("event:/Shot");
	if (deathSound.Is3D() && game->GetPlayer())
	{
		deathSound.Set3DAttributes(Matrix4::CreateTranslation(
			game->GetPlayer()->GetCamera()->GetCameraPos()));
	}
	SetState(EDead);
	game->OnEnemyKilled(this);
}

void EnemyActor::SetRunning(bool running)
{
	if (mAnimSet && running == mRunning)
	{
		return;
	}
	mAnimSet = true;
	mRunning = running;
	Game* game = GetGame();
	if (running)
	{
		float rate = (mState == EHunt) ? 1.1f : 0.7f;
		mMeshComp->PlayAnimation(game->GetAnimation("Assets/CatRunSprint.gpanim"), rate);
	}
	else
	{
		mMeshComp->PlayAnimation(game->GetAnimation("Assets/CatActionIdle.gpanim"));
	}
}
