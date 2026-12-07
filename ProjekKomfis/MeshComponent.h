#pragma once
#include "Component.h"
#include <cstddef>
#include "Math.h"

class MeshComponent : public Component
{
public:
	MeshComponent(class Actor* owner, bool isSkeletal = false);
	~MeshComponent();
	virtual void Draw(class Shader* shader);
	virtual void SetMesh(class Mesh* mesh) { mMesh = mesh; }
	void SetTextureIndex(size_t index) { mTextureIndex = index; }

	void SetVisible(bool visible) { mVisible = visible; }
	bool GetVisible() const { return mVisible; }

	bool GetIsSkeletal() const { return mIsSkeletal; }
	bool GetBoundingSphere(Vector3& outCenter, float& outRadius) const;

	void SetTint(const Vector3& tint) { mTint = tint; }
	const Vector3& GetTint() const { return mTint; }
	void SetEmissive(const Vector3& emissive) { mEmissive = emissive; }
	const Vector3& GetEmissive() const { return mEmissive; }
protected:
	void SetColorUniforms(class Shader* shader);
	class Mesh* mMesh;
	size_t mTextureIndex;
	bool mVisible;
	bool mIsSkeletal;
	Vector3 mTint;
	Vector3 mEmissive;
};