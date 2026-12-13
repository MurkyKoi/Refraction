#include <Core/Utilities.h>
#include <Math/Quaternion.h>

#include "Transform.h"

namespace RUtil = Refraction::Utilities;

namespace Refraction::Math {
	SpatialPoint SpatialPoint::FromWorld(Vector3 worldVec) {
		constexpr auto axisMax = SpatialVoxelSize / 2;
		SpatialPoint result;

		// Get voxel
		const auto voxelPos = (worldVec * (1.0f / axisMax)).Truncated();

		// Get voxel offset
		worldVec -= voxelPos * SpatialVoxelSize;

		result.VoxelPosition = voxelPos;
		result.VoxelOffset = worldVec;

		// Nudge back one voxel if any axis is negative
		if(result.VoxelOffset.x < -axisMax) {
			result.VoxelPosition.x -= 1;
			result.VoxelOffset.x += SpatialVoxelSize;
		}
		if(result.VoxelOffset.y < -axisMax) {
			result.VoxelPosition.y -= 1;
			result.VoxelOffset.y += SpatialVoxelSize;
		}
		if(result.VoxelOffset.z < -axisMax) {
			result.VoxelPosition.z -= 1;
			result.VoxelOffset.z += SpatialVoxelSize;
		}

		return result;
	}

	void SpatialPoint::Translate(const SpatialPoint& delta) {
		VoxelPosition += delta.VoxelPosition;
		VoxelOffset += delta.VoxelOffset;

		// Offset may have gone out of bounds, so calculate a new delta
		const auto [overPosition, overOffset] = FromWorld(VoxelOffset);

		VoxelPosition += overPosition;
		VoxelOffset = overOffset;
	}

	SpatialPoint SpatialPoint::DistanceFrom(const SpatialPoint& other) const {
		// Get offset distance
		const auto thisVoxelOffset = VoxelOffset;
		const auto otherVoxelOffset = other.VoxelOffset;
		const Vector3 voxelOffsetDiff = thisVoxelOffset - otherVoxelOffset;

		// Get voxel distance
		const auto thisVoxelPos = VoxelPosition;
		const auto otherVoxelPos = other.VoxelPosition;
		const Vector3 voxelPosDiff = thisVoxelPos - otherVoxelPos;

		// Combine
		SpatialPoint result;
		result.VoxelPosition = voxelPosDiff;
		result.VoxelOffset = voxelOffsetDiff;
		return result;
	}


	Transform::Transform() {
		Position.VoxelPosition = Vector3(0);
		Position.VoxelOffset = Vector3(0.0f);
		Orientation = Quaternion();
		Scale = Vector3(1.0f);
	}

	Transform::Transform(const Vector3& pos) : Transform() {
		Translate(pos);
	}

	Transform Transform::FromLookAt(const Vector3& eye, const Vector3& target, const Vector3& targetUp) {
		Transform result(eye);
		result.LookAt(target, targetUp);
		return result;
	}

	Transform Transform::FromMatrix(Matrix4 mat) {
		Transform result(mat.GetTranslation());
		result.Orientation = Quaternion(mat.ToQuaternion());
		result.Scale = mat.GetScale();
		return result;
	}

	void Transform::Rotate(const float angle, const Vector3& axis) {
		Orientation *= Quaternion::FromAxisAngle(angle, axis);
	}

	void Transform::Rotate(const Vector3& delta) {
		Orientation *= Quaternion::FromEulerAngles(delta);
	}

	void Transform::Rotate(const Quaternion& delta) {
		Orientation *= delta;
	}

	void Transform::AdjustScale(const Vector3& delta) {
		Scale += delta;
	}

	void Transform::LookAt(const Vector3& target, const Vector3& targetUp) {
		Rotate(Quaternion::LookAt(GetWorldPosition(), target, targetUp).ToEulerAngles());
	}

	Transform Transform::operator*(const Transform& other) const {
		return FromMatrix(ToMatrix() * other.ToMatrix());
	}

	Matrix4 Transform::ToMatrix() const {
		const auto scale = Matrix4::FromScale(Scale);
		const auto rotation = Matrix4::FromRotation(Orientation);
		const auto translation = Matrix4::FromTranslation(GetWorldPosition());
		return scale * rotation * translation;
	}
}
