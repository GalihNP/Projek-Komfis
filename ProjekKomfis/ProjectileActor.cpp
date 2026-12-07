// ----------------------------------------------------------------
// Bullets and debris
// ----------------------------------------------------------------

#include "ProjectileActor.h"
#include "Game.h"
#include "Renderer.h"
#include "PhysWorld.h"
#include "MeshComponent.h"
#include "Mesh.h"
#include "EnemyActor.h"
#include "PlayerActor.h"
#include "Level.h"
#include <random>

ProjectileActor::ProjectileActor(Game* game, Actor* shooter, bool fromPlayer,
	const Vector3& start, const Vector3& dir, int damage)
	:Actor(game)
	,mShooter(shooter)
	,mDir(dir)
	,mSpeed(fromPlayer ? 3200.0f : 1100.0f)
	,mLifeSpan(3.0f)
	,mDamage(damage)
	,mFromPlayer(fromPlayer)
{
	SetPosition(start);
	SetScale(fromPlayer ? 0.4f : 0.75f);
	MeshComponent* mc = new MeshComponent(this);
	mc->SetMesh(game->GetRenderer()->GetMesh("Assets/Sphere.gpmesh"));
	if (fromPlayer)
	{
		mc->SetTint(Vector3(1.0f, 0.9f, 0.4f));
		mc->SetEmissive(Vector3(0.9f, 0.75f, 0.25f));
	}
	else
	{
		mc->SetTint(Vector3(1.0f, 0.3f, 0.1f));
		mc->SetEmissive(Vector3(0.9f, 0.25f, 0.05f));
	}
}

void ProjectileActor::UpdateActor(float deltaTime)
{
	Actor::UpdateActor(deltaTime);

	mLifeSpan -= deltaTime;
	if (mLifeSpan <= 0.0f)
	{
		SetState(EDead);
		return;
	}

	// Sweep the distance travelled this frame so fast bullets can't tunnel
	Vector3 start = GetPosition();
	Vector3 end = start + mDir * mSpeed * deltaTime;
	PhysWorld::CollisionInfo info;
	Game* game = GetGame();
	if (game->GetPhysWorld()->SegmentCast(LineSegment(start, end), info, mShooter))
	{
		Vector3 sparkColor(0.9f, 0.8f, 0.4f);
		if (mFromPlayer)
		{
			EnemyActor* enemy = dynamic_cast<EnemyActor*>(info.mActor);
			if (enemy && !enemy->IsDead())
			{
				enemy->TakeDamage(mDamage);
				sparkColor = Vector3(1.0f, 0.2f, 0.2f);
			}
		}
		else
		{
			PlayerActor* player = dynamic_cast<PlayerActor*>(info.mActor);
			if (player)
			{
				player->TakeDamage(mDamage);
			}
			sparkColor = Vector3(1.0f, 0.35f, 0.1f);
		}
		DebrisActor::SpawnBurst(game, info.mPoint + info.mNormal * 5.0f,
			sparkColor, 4, 250.0f, 0.18f);
		SetState(EDead);
		return;
	}
	SetPosition(end);
}

DebrisActor::DebrisActor(Game* game, const Vector3& pos, const Vector3& velocity,
	const Vector3& color, float scale, float lifeSpan)
	:Actor(game)
	,mVelocity(velocity)
	,mLifeSpan(lifeSpan)
	,mTotalLife(lifeSpan)
	,mStartScale(scale)
{
	SetPosition(pos);
	SetScale(scale);
	MeshComponent* mc = new MeshComponent(this);
	mc->SetMesh(game->GetRenderer()->GetMesh("Assets/Sphere.gpmesh"));
	mc->SetTint(color);
	mc->SetEmissive(color * 0.6f);
}

void DebrisActor::UpdateActor(float deltaTime)
{
	Actor::UpdateActor(deltaTime);
	mLifeSpan -= deltaTime;
	if (mLifeSpan <= 0.0f)
	{
		SetState(EDead);
		return;
	}
	mVelocity.z -= 900.0f * deltaTime;
	Vector3 pos = GetPosition() + mVelocity * deltaTime;
	if (pos.z < kFloorZ + 3.0f)
	{
		pos.z = kFloorZ + 3.0f;
		mVelocity *= 0.5f;
		mVelocity.z = 0.0f;
	}
	SetPosition(pos);
	// Shrink away
	SetScale(mStartScale * (mLifeSpan / mTotalLife));
}

void DebrisActor::SpawnBurst(Game* game, const Vector3& pos,
	const Vector3& color, int count, float speed, float scale)
{
	std::uniform_real_distribution<float> unit(-1.0f, 1.0f);
	std::mt19937& rng = game->GetRandom();
	for (int i = 0; i < count; i++)
	{
		Vector3 v(unit(rng), unit(rng), unit(rng) * 0.5f + 0.7f);
		v.Normalize();
		new DebrisActor(game, pos, v * speed * (0.6f + 0.4f * (unit(rng) + 1.0f)),
			color, scale, 0.45f + 0.25f * (unit(rng) + 1.0f));
	}
}
