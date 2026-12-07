#pragma once
#include <vector>
#include <functional>
#include "Math.h"
#include "Collision.h"

class PhysWorld
{
public:
	PhysWorld(class Game* game);

	struct CollisionInfo
	{
		Vector3 mPoint;
		Vector3 mNormal;
		class BoxComponent* mBox;
		class Actor* mActor;
	};

	bool SegmentCast(const LineSegment& l, CollisionInfo& outColl);
	bool SegmentCast(const LineSegment& l, CollisionInfo& outColl,
		class Actor* ignore);
	bool SegmentCastFiltered(const LineSegment& l, CollisionInfo& outColl,
		std::function<bool(class Actor*)> filter);

	void TestPairwise(std::function<void(class Actor*, class Actor*)> f);
	void TestSweepAndPrune(std::function<void(class Actor*, class Actor*)> f);

	void AddBox(class BoxComponent* box);
	void RemoveBox(class BoxComponent* box);
private:
	class Game* mGame;
	std::vector<class BoxComponent*> mBoxes;
};
