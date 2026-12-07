#include "MeshComponent.h"
#include "Shader.h"
#include "Mesh.h"
#include "Actor.h"
#include "Game.h"
#include "Renderer.h"
#include "Texture.h"
#include "VertexArray.h"

MeshComponent::MeshComponent(Actor* owner, bool isSkeletal)
	:Component(owner)
	,mMesh(nullptr)
	,mTextureIndex(0)
	,mVisible(true)
	,mIsSkeletal(isSkeletal)
	,mTint(1.0f, 1.0f, 1.0f)
	,mEmissive(Vector3::Zero)
{
	mOwner->GetGame()->GetRenderer()->AddMeshComp(this);
}

MeshComponent::~MeshComponent()
{
	mOwner->GetGame()->GetRenderer()->RemoveMeshComp(this);
}

void MeshComponent::Draw(Shader* shader)
{
	if (mMesh)
	{
		shader->SetMatrixUniform("uWorldTransform",
			mOwner->GetWorldTransform());
		shader->SetFloatUniform("uSpecPower", mMesh->GetSpecPower());
		SetColorUniforms(shader);
		Texture* t = mMesh->GetTexture(mTextureIndex);
		if (t)
		{
			t->SetActive();
		}
		VertexArray* va = mMesh->GetVertexArray();
		va->SetActive();
		glDrawElements(GL_TRIANGLES, va->GetNumIndices(), GL_UNSIGNED_INT, nullptr);
	}
}

void MeshComponent::SetColorUniforms(Shader* shader)
{
	shader->SetVectorUniform("uTint", mTint);
	shader->SetVectorUniform("uEmissive", mEmissive);
}

bool MeshComponent::GetBoundingSphere(Vector3& outCenter, float& outRadius) const
{
	if (!mMesh)
	{
		return false;
	}
	outCenter = mOwner->GetPosition();
	outRadius = mMesh->GetRadius() * mOwner->GetScale();
	return true;
}
