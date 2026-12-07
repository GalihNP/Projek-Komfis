// ----------------------------------------------------------------
// Glowing bullets (player and enemy) plus small debris particles
// ----------------------------------------------------------------

#pragma once
#include "Actor.h"

class ProjectileActor : public Actor
{
public:
	// shooter is never hit by its own bullet
	ProjectileActor(class Game* game, class Actor* shooter, bool fromPlayer,
		const Vector3& start, const Vector3& dir, int damage);

	void UpdateActor(float deltaTime) override;
private:
	class Actor* mShooter;
	Vector3 mDir;
	float mSpeed;
	float mLifeSpan;
	int mDamage;
	bool mFromPlayer;
};

// Short-lived bouncing-free particle used for impacts and deaths
class DebrisActor : public Actor
{
public:
	DebrisActor(class Game* game, const Vector3& pos, const Vector3& velocity,
		const Vector3& color, float scale, float lifeSpan);

	void UpdateActor(float deltaTime) override;

	// Spawn a burst of debris
	static void SpawnBurst(class Game* game, const Vector3& pos,
		const Vector3& color, int count, float speed, float scale);
private:
	Vector3 mVelocity;
	float mLifeSpan;
	float mTotalLife;
	float mStartScale;
};
