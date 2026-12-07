// ----------------------------------------------------------------
// From Game Programming in C++ by Sanjay Madhav
// Copyright (C) 2017 Sanjay Madhav. All rights reserved.
// 
// Released under the BSD License
// See LICENSE in root directory for full details.
// ----------------------------------------------------------------

#pragma once
#include "Component.h"
#include <cstddef>
#include "Math.h"

class MeshComponent : public Component
{
public:
	MeshComponent(class Actor* owner, bool isSkeletal = false);
	~MeshComponent();
	// Draw this mesh component
	virtual void Draw(class Shader* shader);
	// Set the mesh/texture index used by mesh component
	virtual void SetMesh(class Mesh* mesh) { mMesh = mesh; }
	void SetTextureIndex(size_t index) { mTextureIndex = index; }

	void SetVisible(bool visible) { mVisible = visible; }
	bool GetVisible() const { return mVisible; }

	bool GetIsSkeletal() const { return mIsSkeletal; }
	// World-space bounding sphere (used for frustum culling).
	// Returns false if there's no mesh.
	bool GetBoundingSphere(Vector3& outCenter, float& outRadius) const;

	// Color multiplier applied to the lit texture (1,1,1 = unchanged)
	void SetTint(const Vector3& tint) { mTint = tint; }
	const Vector3& GetTint() const { return mTint; }
	// Color added on top (used for glowing bullets / hit flashes)
	void SetEmissive(const Vector3& emissive) { mEmissive = emissive; }
	const Vector3& GetEmissive() const { return mEmissive; }
protected:
	// Sets uTint/uEmissive on the shader
	void SetColorUniforms(class Shader* shader);
	class Mesh* mMesh;
	size_t mTextureIndex;
	bool mVisible;
	bool mIsSkeletal;
	Vector3 mTint;
	Vector3 mEmissive;
};