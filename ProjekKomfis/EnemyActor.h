// ----------------------------------------------------------------
// Enemy: patrols its room, hunts and shoots the player on sight
// ----------------------------------------------------------------

#pragma once
#include "Actor.h"

class EnemyActor : public Actor
{
public:
	EnemyActor(class Game* game, int room);
	~EnemyActor();

	void UpdateActor(float deltaTime) override;

	void SetYaw(float yaw);
	void TakeDamage(int amount);
	// Start hunting towards a position where the player was seen
	void Alert(const Vector3& lastSeenPos);

	bool IsDead() const { return mHealth <= 0; }
	int GetRoom() const { return mRoom; }
private:
	enum AIState
	{
		EIdle,    // standing around
		EPatrol,  // walking to a random spot in its room
		EHunt     // chasing / shooting the player
	};

	bool CanSeePlayer();
	void TurnTowards(const Vector3& point, float deltaTime);
	bool MoveTowards(const Vector3& point, float speed, float deltaTime);
	void KeepDistanceFromOthers();
	void FireAtPlayer();
	void SetRunning(bool running);
	void Die();
	float RandomRange(float min, float max);

	class SkeletalMeshComponent* mMeshComp;
	class BoxComponent* mBox;
	class AudioComponent* mAudioComp;

	AIState mState;
	int mRoom;
	int mHealth;
	float mYaw;
	Vector3 mPatrolTarget;
	Vector3 mLastSeenPos;
	float mStateTimer;
	float mSightTimer;
	float mFireTimer;
	float mHuntTimer;
	float mFlashTimer;
	bool mSeesPlayer;
	bool mRunning;
	bool mAnimSet;
};
