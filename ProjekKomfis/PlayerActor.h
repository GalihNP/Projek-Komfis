#pragma once
#include "Actor.h"
#include "SoundEvent.h"
#include <vector>

class PlayerActor : public Actor
{
public:
	PlayerActor(class Game* game);

	void ActorInput(const uint8_t* keys) override;
	void UpdateActor(float deltaTime) override;

	void SetYaw(float yaw);

	void ToggleCameraMode();
	class PlayerCamera* GetCamera() { return mCamera; }

	void TakeDamage(int amount);
	void Heal(int amount);
	int GetHealth() const { return mHealth; }
	int GetMaxHealth() const { return 100; }
	bool IsDead() const { return mHealth <= 0; }
	float GetHurtTimer() const { return mHurtTimer; }

	void SetControlEnabled(bool enabled) { mControlEnabled = enabled; }
private:
	void Fire();
	Vector3 GetMuzzlePos() const;
	void UpdateRifle();
	void UpdateAnimation(bool moving);
	void UpdateShotSounds();

	class SkeletalMeshComponent* mMeshComp;
	class PlayerCamera* mCamera;
	class BoxComponent* mBox;
	class AudioComponent* mAudioComp;
	std::vector<SoundEvent> mShotSounds;
	class Actor* mRifle;
	class MeshComponent* mRifleMesh;

	Vector3 mMoveInput;
	bool mSprint;
	bool mWantFire;
	bool mControlEnabled;

	float mYaw;
	float mVertSpeed;
	bool mOnGround;

	float mFireCooldown;
	int mHealth;
	float mHurtTimer;

	enum AnimState { EAnimNone, EAnimIdle, EAnimRun, EAnimSprint };
	AnimState mAnimState;
};
