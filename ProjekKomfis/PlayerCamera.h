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

	void UpdateView(float deltaTime);
	void SnapToTarget();

	void ToggleMode();
	void SetMode(Mode mode);
	Mode GetMode() const { return mMode; }

	void AddPitch(float delta);
	float GetPitch() const { return mPitch; }

	const Vector3& GetCameraPos() const { return mCameraPos; }
	Vector3 GetViewForward() const;
	Vector3 GetViewUp() const;

	bool IsInsideHead() const { return mCurDist < 60.0f; }
	bool IsTooCloseToOwner() const { return mActualDist < 130.0f; }
private:
	void GetTargets(float& outDist, float& outShoulder, float& outHeight) const;
	void ClampPitch();

	Mode mMode;
	float mPitch;
	float mCurDist;
	float mCurShoulder;
	float mCurHeight;
	Vector3 mCameraPos;
	float mActualDist;
};
