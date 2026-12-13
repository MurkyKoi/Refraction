#pragma once

#include <Math/Common.h>
#include <Math/Vector.h>
#include <Math/Quaternion.h>
#include <Math/Matrix.h>

namespace Refraction::Math {
	constexpr int SpatialVoxelSize = 128;
	struct SpatialPoint {
		Vector3 VoxelPosition = Vector3::Zero();
		Vector3 VoxelOffset = Vector3::Zero();

		// Converts a standard vector to a SpatialPoint
		static SpatialPoint FromWorld(Vector3 worldVec);

		// Converts this SpatialPoint back into a standard vector
		[[nodiscard]] Vector3 ToWorld() const { return VoxelOffset + (VoxelPosition * SpatialVoxelSize); }

		// Invert
		SpatialPoint operator-() const {
			auto copy = *this;
			copy.VoxelPosition *= -1;
			copy.VoxelOffset *= -1;
			return copy;
		}

		void Translate(const SpatialPoint& delta);
		void Translate(const Vector3& delta) { Translate(FromWorld(delta)); }

		SpatialPoint DistanceFrom(const SpatialPoint& other) const;
	};

	class Transform {
	public:
		SpatialPoint Position;
		Quaternion Orientation;
		Vector3 Scale;

		Transform();

		explicit Transform(const Vector3& pos);

		// Creates a Transform looking at a target
		static Transform FromLookAt(const Vector3& eye, const Vector3& target, const Vector3& targetUp = Vector3::Up());
		// Creates a Transform from a Matrix4
		static Transform FromMatrix(Matrix4 mat);

		void Translate(const Vector3 &delta) { Position.Translate(delta); }
		// Rotate using an angle (degrees) axis
		void Rotate(float angle, const Vector3 &axis);
		// Rotate using Euler angles (degrees)
		void Rotate(const Vector3 &delta);
		// Rotate using a Quaternion
		void Rotate(const Quaternion& delta);
		void AdjustScale(const Vector3 &delta);
		// Rotates the Transform to look at a target
		void LookAt(const Vector3& target, const Vector3& targetUp = Vector3::Up());

		// Combines this transform with another
		Transform operator*(const Transform& other) const;

		// Generates the Transform's matrix
		[[nodiscard]] Matrix4 ToMatrix() const;
		[[nodiscard]] Vector3 GetWorldPosition() const { return Position.ToWorld(); }
		[[nodiscard]] Vector3 GetForwardVector() const { return Orientation.Forward(); }
		[[nodiscard]] Vector3 GetRightVector() const { return Orientation.Right(); }
		[[nodiscard]] Vector3 GetUpVector() const { return Orientation.Up(); }

		[[nodiscard]] std::string ToString(const PrintFormatArgs fmtArgs = PrintFormatArgs()) const {
			const auto gridIndexStr = Position.VoxelPosition.ToString({ .AsInt = true, .Pretty = fmtArgs.Pretty });
			const auto cellPosStr = Position.VoxelOffset.ToString({ .AsInt = fmtArgs.AsInt, .Pretty = fmtArgs.Pretty });
			const auto orientationStr = Orientation.ToString({ .AsInt = fmtArgs.AsInt, .Pretty = fmtArgs.Pretty });
			const auto scaleStr = Scale.ToString({ .AsInt = fmtArgs.AsInt, .Pretty = fmtArgs.Pretty });
			if (fmtArgs.Pretty) {
				return std::string("Position: [GridIndex: " + gridIndexStr + ", CellPosition: " + cellPosStr + "]\nOrientation: " + orientationStr + "\nScale: " + scaleStr);
			}
			return std::string("{[" + gridIndexStr + ", " + cellPosStr + "], " + orientationStr + ", " + scaleStr + "}");
		}
	};
}