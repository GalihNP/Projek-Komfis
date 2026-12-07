#include "PlayerCamera.h"
#include "Actor.h"
#include "Game.h"
#include "PhysWorld.h"
#include "WallActor.h"
#include "PlaneActor.h"

namespace
{
	const float cTPSDist = 330.0f;
	const float cTPSShoulder = 55.0f;
	const float cTPSHeight = 175.0f;
	const float cFPSHeight = 195.0f;
	const float cBlendSpeed = 10.0f;
	const float cWallPadding = 20.0f;
}

PlayerCamera::PlayerCamera(Actor* owner)
	:CameraComponent(owner)
	,mMode(EFirstPerson)
	,mPitch(-0.15f)
	,mCurDist(0.0f)
	,mCurShoulder(0.0f)
	,mCurHeight(cFPSHeight)
	,mCameraPos(Vector3::Zero)
	,mActualDist(0.0f)
{
}

void PlayerCamera::GetTargets(float& outDist, float& outShoulder, float& outHeight) const
{
	if (mMode == EThirdPerson)
	{
		outDist = cTPSDist;
		outShoulder = cTPSShoulder;
		outHeight = cTPSHeight;
	}
	else
	{
		outDist = 0.0f;
		outShoulder = 0.0f;
		outHeight = cFPSHeight;
	}
}

void PlayerCamera::ToggleMode()
{
	SetMode(mMode == EThirdPerson ? EFirstPerson : EThirdPerson);
}

void PlayerCamera::SetMode(Mode mode)
{
	mMode = mode;
	ClampPitch();
}

void PlayerCamera::AddPitch(float delta)
{
	mPitch += delta;
	ClampPitch();
}

void PlayerCamera::ClampPitch()
{
	float maxUp = Math::ToRadians(mMode == EThirdPerson ? 50.0f : 80.0f);
	float maxDown = Math::ToRadians(mMode == EThirdPerson ? 65.0f : 80.0f);
	mPitch = Math::Clamp(mPitch, -maxDown, maxUp);
}

Vector3 PlayerCamera::GetViewForward() const
{
	return mOwner->GetForward() * Math::Cos(mPitch) +
		Vector3::UnitZ * Math::Sin(mPitch);
}

Vector3 PlayerCamera::GetViewUp() const
{
	return Vector3::UnitZ * Math::Cos(mPitch) -
		mOwner->GetForward() * Math::Sin(mPitch);
}

void PlayerCamera::SnapToTarget()
{
	GetTargets(mCurDist, mCurShoulder, mCurHeight);
	UpdateView(0.0f);
}

void PlayerCamera::UpdateView(float deltaTime)
{
	float targetDist, targetShoulder, targetHeight;
	GetTargets(targetDist, targetShoulder, targetHeight);
	float f = Math::Min(1.0f, deltaTime * cBlendSpeed);
	mCurDist = Math::Lerp(mCurDist, targetDist, f);
	mCurShoulder = Math::Lerp(mCurShoulder, targetShoulder, f);
	mCurHeight = Math::Lerp(mCurHeight, targetHeight, f);
	if (Math::Abs(mCurDist - targetDist) < 1.0f)
	{
		mCurDist = targetDist;
		mCurShoulder = targetShoulder;
	}

	Vector3 forward = GetViewForward();
	Vector3 pivot = mOwner->GetPosition() + Vector3::UnitZ * mCurHeight;
	Vector3 desired = pivot - forward * mCurDist +
		mOwner->GetRight() * mCurShoulder;

	if (mCurDist > 1.0f)
	{
		LineSegment l(pivot, desired);
		PhysWorld::CollisionInfo info;
		PhysWorld* phys = mOwner->GetGame()->GetPhysWorld();
		bool hit = phys->SegmentCastFiltered(l, info, [](Actor* a) {
			return dynamic_cast<WallActor*>(a) != nullptr ||
				dynamic_cast<PlaneActor*>(a) != nullptr;
		});
		if (hit)
		{
			Vector3 back = pivot - info.mPoint;
			float len = back.Length();
			if (len > 0.001f)
			{
				back *= 1.0f / len;
			}
			desired = info.mPoint + back * Math::Min(cWallPadding, len);
		}
	}

	mCameraPos = desired;
	mActualDist = (mCameraPos - pivot).Length();
	Matrix4 view = Matrix4::CreateLookAt(mCameraPos,
		mCameraPos + forward * 100.0f, Vector3::UnitZ);
	SetViewMatrix(view);
}
