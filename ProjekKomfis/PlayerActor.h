// ----------------------------------------------------------------
// The player: WASD movement, mouse look, shooting, jumping,
// health, and a TPS/FPS switchable camera.
// ----------------------------------------------------------------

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

	// Face a direction (radians around +Z, 0 = +X)
	void SetYaw(float yaw);

	void ToggleCameraMode();
	class PlayerCamera* GetCamera() { return mCamera; }

	void TakeDamage(int amount);
	void Heal(int amount);
	int GetHealth() const { return mHealth; }
	int GetMaxHealth() const { return 100; }
	bool IsDead() const { return mHealth <= 0; }
	// > 0 right after taking damage (for HUD feedback)
	float GetHurtTimer() const { return mHurtTimer; }

	// Disable input (when dead / mission over)
	void SetControlEnabled(bool enabled) { mControlEnabled = enabled; }
private:
	void Fire();
	Vector3 GetMuzzlePos() const;
	void UpdateRifle();
	void UpdateAnimation(bool moving);
	// Keep shot sounds on the camera so they stay put relative to the
	// listener while the player walks (instead of being left behind)
	void UpdateShotSounds();

	class SkeletalMeshComponent* mMeshComp;
	class PlayerCamera* mCamera;
	class BoxComponent* mBox;
	class AudioComponent* mAudioComp;
	std::vector<SoundEvent> mShotSounds;
	// First-person weapon model
	class Actor* mRifle;
	class MeshComponent* mRifleMesh;

	// Input state (x = forward, y = strafe)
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
