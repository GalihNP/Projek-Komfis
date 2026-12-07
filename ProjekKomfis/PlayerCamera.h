// ----------------------------------------------------------------
// Player camera with two modes:
//   Third person (TPS): over-the-shoulder, pulled in front of walls
//   First person (FPS): at the character's eyes
// Switching blends smoothly between the two.
// ----------------------------------------------------------------

#pragma once
#include "CameraComponent.h"

class PlayerCamera : public CameraComponent
{
public:
	enum Mode
	{
		EThirdPerson,
		EFirstPerson
	};

	PlayerCamera(class Actor* owner);

	// The owner calls this after it has moved this frame
	// (so the view never lags a frame behind the player)
	void UpdateView(float deltaTime);
	// Jump straight to the target position (no blending)
	void SnapToTarget();

	void ToggleMode();
	void SetMode(Mode mode);
	Mode GetMode() const { return mMode; }

	// Pitch in radians, positive = looking up
	void AddPitch(float delta);
	float GetPitch() const { return mPitch; }

	const Vector3& GetCameraPos() const { return mCameraPos; }
	// Direction the camera is looking (yaw from owner + pitch)
	Vector3 GetViewForward() const;
	Vector3 GetViewUp() const;

	// True when the camera is (nearly) inside the character's head,
	// i.e. the character mesh should be hidden
	bool IsInsideHead() const { return mCurDist < 60.0f; }
	// True when walls have pushed the camera so close that the
	// character would block the view (so it should be hidden)
	bool IsTooCloseToOwner() const { return mActualDist < 130.0f; }
private:
	void GetTargets(float& outDist, float& outShoulder, float& outHeight) const;
	void ClampPitch();

	Mode mMode;
	float mPitch;
	// Current (blended) values
	float mCurDist;
	float mCurShoulder;
	float mCurHeight;
	Vector3 mCameraPos;
	// Distance from the pivot after wall collision
	float mActualDist;
};
