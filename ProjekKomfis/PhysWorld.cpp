#include "PhysWorld.h"
#include <algorithm>
#include "BoxComponent.h"
#include <SDL/SDL.h>

PhysWorld::PhysWorld(Game* game)
	:mGame(game)
{
}

bool PhysWorld::SegmentCast(const LineSegment& l, CollisionInfo& outColl)
{
	return SegmentCastFiltered(l, outColl, nullptr);
}

bool PhysWorld::SegmentCast(const LineSegment& l, CollisionInfo& outColl,
	Actor* ignore)
{
	return SegmentCastFiltered(l, outColl,
		[ignore](Actor* a) { return a != ignore; });
}

bool PhysWorld::SegmentCastFiltered(const LineSegment& l, CollisionInfo& outColl,
	std::function<bool(Actor*)> filter)
{
	AABB segBox(l.mStart, l.mStart);
	segBox.UpdateMinMax(l.mEnd);
	bool collided = false;
	float closestT = Math::Infinity;
	Vector3 norm;
	for (auto box : mBoxes)
	{
		if (!Intersect(segBox, box->GetWorldBox()))
		{
			continue;
		}
		if (filter && !filter(box->GetOwner()))
		{
			continue;
		}
		float t;
		if (Intersect(l, box->GetWorldBox(), t, norm))
		{
			if (t < closestT)
			{
				closestT = t;
				outColl.mPoint = l.PointOnSegment(t);
				outColl.mNormal = norm;
				outColl.mBox = box;
				outColl.mActor = box->GetOwner();
				collided = true;
			}
		}
	}
	return collided;
}

void PhysWorld::TestPairwise(std::function<void(Actor*, Actor*)> f)
{
	for (size_t i = 0; i < mBoxes.size(); i++)
	{
		for (size_t j = i + 1; j < mBoxes.size(); j++)
		{
			BoxComponent* a = mBoxes[i];
			BoxComponent* b = mBoxes[j];
			if (Intersect(a->GetWorldBox(), b->GetWorldBox()))
			{
				f(a->GetOwner(), b->GetOwner());
			}
		}
	}
}

void PhysWorld::TestSweepAndPrune(std::function<void(Actor*, Actor*)> f)
{
	std::sort(mBoxes.begin(), mBoxes.end(),
		[](BoxComponent* a, BoxComponent* b) {
			return a->GetWorldBox().mMin.x <
				b->GetWorldBox().mMin.x;
	});

	for (size_t i = 0; i < mBoxes.size(); i++)
	{
		BoxComponent* a = mBoxes[i];
		float max = a->GetWorldBox().mMax.x;
		for (size_t j = i + 1; j < mBoxes.size(); j++)
		{
			BoxComponent* b = mBoxes[j];
			if (b->GetWorldBox().mMin.x > max)
			{
				break;
			}
			else if (Intersect(a->GetWorldBox(), b->GetWorldBox()))
			{
				f(a->GetOwner(), b->GetOwner());
			}
		}
	}
}

void PhysWorld::AddBox(BoxComponent* box)
{
	mBoxes.emplace_back(box);
}

void PhysWorld::RemoveBox(BoxComponent* box)
{
	auto iter = std::find(mBoxes.begin(), mBoxes.end(), box);
	if (iter != mBoxes.end())
	{
		std::iter_swap(iter, mBoxes.end() - 1);
		mBoxes.pop_back();
	}
}
