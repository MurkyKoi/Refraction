#pragma once

#include <stdexcept>
#include <string>

#include <Math/Common.h>

namespace Refraction::Math {
	// Vector with 2 components. Not SIMD accelerated as it does not align in the registers
	class Vector2 {
	public:
		float x = 0.0f;
	    float y = 0.0f;

	    Vector2() noexcept = default;
	    Vector2(const float x, const float y) noexcept : x(x), y(y) {}
	    Vector2(const int x, const int y) noexcept : x(static_cast<float>(x)), y(static_cast<float>(y)) {}
	    explicit Vector2(const float n) noexcept : x(n), y(n) {}
	    explicit Vector2(const int n) noexcept : x(static_cast<float>(n)), y(static_cast<float>(n)) {}

	    Vector2(const Vector2&) noexcept = default;
	    Vector2& operator=(const Vector2&) noexcept = default;

	    Vector2 operator-() const noexcept { return {-x, -y}; }

	    Vector2 operator+(const Vector2& v2) const noexcept { return {x + v2.x, y + v2.y}; }
	    Vector2 operator-(const Vector2& v2) const noexcept { return {x - v2.x, y - v2.y}; }
	    Vector2 operator*(const Vector2& v2) const noexcept { return {x * v2.x, y * v2.y}; }
	    Vector2 operator*(const float n) const noexcept { return {x * n, y * n}; }

	    Vector2& operator+=(const Vector2& v2) noexcept { x += v2.x; y += v2.y; return *this; }
	    Vector2& operator-=(const Vector2& v2) noexcept { x -= v2.x; y -= v2.y; return *this; }
	    Vector2& operator*=(const Vector2& v2) noexcept { x *= v2.x; y *= v2.y; return *this; }
	    Vector2& operator*=(const float n) noexcept { x *= n; y *= n; return *this; }

	    bool operator==(const Vector2& v2) const noexcept = default;
	    bool operator<(const Vector2& v2) const noexcept { return (x < v2.x) && (y < v2.y); }
	    bool operator>(const Vector2& v2) const noexcept { return (x > v2.x) && (y > v2.y); }

	    float& operator[](const unsigned int index) {
	        if (index == 0) return x;
	        if (index == 1) return y;
	        throw std::runtime_error("Index out of range");
	    }
	    float operator[](const unsigned int index) const {
	        if (index == 0) return x;
	        if (index == 1) return y;
	        throw std::runtime_error("Index out of range");
	    }

	    void Normalise() noexcept {
		    if (const float mag = Magnitude(); mag > 0.0f) *this *= (1.0f / mag);
	    }

		// Rotates this vector by the angle (radians)
		void Rotate(const float angle) noexcept {
	    	x = x * std::cos(angle) - y * std::sin(angle);
	    	y = x * std::sin(angle) + y * std::cos(angle);
	    }

	    [[nodiscard]] float Magnitude() const noexcept { return std::sqrt(x * x + y * y); }
	    [[nodiscard]] float Dot(const Vector2& v2) const noexcept { return x * v2.x + y * v2.y; }
	    [[nodiscard]] float Distance(const Vector2& v2) const noexcept {
	        const float dx = x - v2.x;
	        const float dy = y - v2.y;
	        return std::sqrt(dx * dx + dy * dy);
	    }

		// Returns a normalised copy
	    [[nodiscard]] Vector2 Normalised() const noexcept {
	        Vector2 copy = *this;
	        copy.Normalise();
	        return copy;
	    }

		// Returns a rotated copy
		[[nodiscard]] Vector2 Rotated(const float angle) const noexcept {
	    	Vector2 copy = *this;
	    	copy.Rotate(angle);
	    	return copy;
	    }

	    [[nodiscard]] std::string ToString(const PrintFormatArgs fmtArgs = PrintFormatArgs()) const {
	        const std::string xStr = fmtArgs.AsInt ? std::to_string(static_cast<int>(x)) : std::to_string(x);
	        const std::string yStr = fmtArgs.AsInt ? std::to_string(static_cast<int>(y)) : std::to_string(y);
	        if (fmtArgs.Pretty) return "x: " + xStr + "\ny: " + yStr;
	        return "{" + xStr + ", " + yStr + "}";
	    }
	};

	class Vector3 {
	public:
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;

		static Vector3 Front() noexcept { return {0.0f, 0.0f, -1.0f}; }
		static Vector3 Right() noexcept { return {1.0f, 0.0f, 0.0f}; }
		static Vector3 Up() noexcept { return {0.0f, 1.0f, 0.0f}; }
		static Vector3 X() noexcept { return {1.0f, 0.0f, 0.0f}; }
		static Vector3 Y() noexcept { return {0.0f, 1.0f, 0.0f}; }
		static Vector3 Z() noexcept { return {0.0f, 0.0f, 1.0f}; }
		static Vector3 Zero() noexcept { return Vector3(0.0f); }
		static Vector3 One() noexcept { return Vector3(1.0f); }

		Vector3() noexcept = default;
		Vector3(const float x, const float y, const float z) noexcept : x(x), y(y), z(z) {}
		Vector3(const int x, const int y, const int z) noexcept : x(static_cast<float>(x)), y(static_cast<float>(y)), z(static_cast<float>(z)) {}
		explicit Vector3(const float n) noexcept : x(n), y(n), z(n) {}
		explicit Vector3(const int n) noexcept : x(static_cast<float>(n)), y(static_cast<float>(n)), z(static_cast<float>(n)) {}
		Vector3(const Vector2& v, const float z) noexcept : x(v.x), y(v.y), z(z) {}

		Vector3(const Vector3&) noexcept = default;
		Vector3& operator=(const Vector3&) noexcept = default;

		// Swizzle into a Vector2
		[[nodiscard]] Vector2 xy() const noexcept { return {x, y}; }

		Vector3 operator-() const noexcept { return {-x, -y, -z}; }

		Vector3 operator+(const Vector3& v2) const noexcept { return {x + v2.x, y + v2.y, z + v2.z}; }
		Vector3 operator-(const Vector3& v2) const noexcept { return {x - v2.x, y - v2.y, z - v2.z}; }
		Vector3 operator*(const Vector3& v2) const noexcept { return {x * v2.x, y * v2.y, z * v2.z}; }
		Vector3 operator*(const float n) const noexcept { return {x * n, y * n, z * n}; }

		Vector3& operator+=(const Vector3& v2) noexcept { x += v2.x; y += v2.y; z += v2.z; return *this; }
		Vector3& operator-=(const Vector3& v2) noexcept { x -= v2.x; y -= v2.y; z -= v2.z; return *this; }
		Vector3& operator*=(const Vector3& v2) noexcept { x *= v2.x; y *= v2.y; z *= v2.z; return *this; }
		Vector3& operator*=(const float n) noexcept { x *= n; y *= n; z *= n; return *this; }

		bool operator==(const Vector3& v2) const noexcept = default;
		bool operator<(const Vector3& v2) const noexcept { return (x < v2.x) && (y < v2.y) && (z < v2.z); }
		bool operator>(const Vector3& v2) const noexcept { return (x > v2.x) && (y > v2.y) && (z > v2.z); }

		float& operator[](const unsigned int index) {
			if(index == 0) return x;
			if(index == 1) return y;
			if(index == 2) return z;
			throw std::runtime_error("Index out of range");
		}

		float operator[](const unsigned int index) const {
			if(index == 0) return x;
			if(index == 1) return y;
			if(index == 2) return z;
			throw std::runtime_error("Index out of range");
		}

		Vector3 operator*(const Vector2& v2) const noexcept { return { x * v2.x, y * v2.y, z }; }
		Vector3 operator+(const Vector2& v2) const noexcept { return { x + v2.x, y + v2.y, z }; }
		Vector3 operator-(const Vector2& v2) const noexcept { return { x - v2.x, y - v2.y, z }; }

		void Normalise() noexcept {
			const __m128 v = LoadSIMD(*this);
			if (const __m128 lenSq = _mm_dp_ps(v, v, 0x7F); _mm_cvtss_f32(lenSq) > 0.0f) {
				StoreSIMD(*this, _mm_div_ps(v, _mm_sqrt_ps(lenSq)));
			}
		}

		// Truncates components to integers
		void Truncate() noexcept {
			StoreSIMD(*this, _mm_round_ps(LoadSIMD(*this), _MM_FROUND_TO_ZERO | _MM_FROUND_NO_EXC));
		}

		[[nodiscard]] float Magnitude() const noexcept {
			const __m128 v = LoadSIMD(*this);
			return _mm_cvtss_f32(_mm_sqrt_ss(_mm_dp_ps(v, v, 0x71)));
		}

		[[nodiscard]] float Dot(const Vector3& v2) const noexcept {
			return _mm_cvtss_f32(_mm_dp_ps(LoadSIMD(*this), LoadSIMD(v2), 0x71));
		}

		[[nodiscard]] float Distance(const Vector3& v2) const noexcept {
			const __m128 diff = _mm_sub_ps(LoadSIMD(*this), LoadSIMD(v2));
			return _mm_cvtss_f32(_mm_sqrt_ss(_mm_dp_ps(diff, diff, 0x71)));
		}

		[[nodiscard]] Vector3 Cross(const Vector3& v2) const noexcept {
			const __m128 a = LoadSIMD(*this);
			const __m128 b = LoadSIMD(v2);

			const __m128 a_yzx = _mm_shuffle_ps(a, a, _MM_SHUFFLE(3, 0, 2, 1));
			const __m128 b_zxy = _mm_shuffle_ps(b, b, _MM_SHUFFLE(3, 1, 0, 2));
			const __m128 a_zxy = _mm_shuffle_ps(a, a, _MM_SHUFFLE(3, 1, 0, 2));
			const __m128 b_yzx = _mm_shuffle_ps(b, b, _MM_SHUFFLE(3, 0, 2, 1));

			Vector3 out;
			StoreSIMD(out, _mm_sub_ps(_mm_mul_ps(a_yzx, b_zxy), _mm_mul_ps(a_zxy, b_yzx)));
			return out;
		}

		[[nodiscard]] Vector3 Normalised() const noexcept {
			Vector3 copy = *this;
			copy.Normalise();
			return copy;
		}

		// Returns a Vector3 with components truncated to integers
		[[nodiscard]] Vector3 Truncated() const noexcept {
			Vector3 copy = *this;
			copy.Truncate();
			return copy;
		}

		[[nodiscard]] std::string ToString(const PrintFormatArgs fmtArgs = PrintFormatArgs()) const {
			const std::string xStr = fmtArgs.AsInt ? std::to_string(static_cast<int>(x)) : std::to_string(x);
			const std::string yStr = fmtArgs.AsInt ? std::to_string(static_cast<int>(y)) : std::to_string(y);
			const std::string zStr = fmtArgs.AsInt ? std::to_string(static_cast<int>(z)) : std::to_string(z);
			if (fmtArgs.Pretty) return "x: " + xStr + "\ny: " + yStr + "\nz: " + zStr;
			return "{" + xStr + ", " + yStr + ", " + zStr + "}";
		}
	private:
		[[nodiscard]] static __m128 LoadSIMD(const Vector3& v) noexcept {
			const __m128 xy = _mm_castpd_ps(_mm_load_sd(reinterpret_cast<const double*>(&v.x)));
			const __m128 z  = _mm_load_ss(&v.z);
			return _mm_movelh_ps(xy, z);
		}

		static void StoreSIMD(Vector3& out, const __m128 v) noexcept {
			_mm_store_sd(reinterpret_cast<double*>(&out.x), _mm_castps_pd(v));
			_mm_store_ss(&out.z, _mm_movehl_ps(v, v));
		}
	};

	// Fits neatly in 16 bytes
	class alignas(16) Vector4 {
	public:
		float x = 0.0f;
		float y = 0.0f;
		float z = 0.0f;
		float w = 0.0f;

		Vector4() noexcept = default;
		Vector4(const float x, const float y, const float z, const float w) noexcept : x(x), y(y), z(z), w(w) {}
		explicit Vector4(const float n) noexcept : x(n), y(n), z(n), w(n) {}
		Vector4(const Vector3& v, const float w) noexcept : x(v.x), y(v.y), z(v.z), w(w) {}
		Vector4(const Vector2& v, const float z, const float w) noexcept : x(v.x), y(v.y), z(z), w(w) {}

		Vector4(const Vector4&) noexcept = default;
		Vector4& operator=(const Vector4&) noexcept = default;

		[[nodiscard]] Vector3 xyz() const noexcept { return {x, y, z}; }
		[[nodiscard]] Vector2 xy() const noexcept { return {x, y}; }

		Vector4 operator-() const noexcept {
			Vector4 out;
			_mm_store_ps(&out.x, _mm_xor_ps(_mm_load_ps(&x), _mm_set1_ps(-0.0f)));
			return out;
		}


		Vector4 operator+(const Vector4& v2) const noexcept {
			Vector4 out;
			_mm_store_ps(&out.x, _mm_add_ps(_mm_load_ps(&x), _mm_load_ps(&v2.x)));
			return out;
		}

		Vector4 operator-(const Vector4& v2) const noexcept {
			Vector4 out;
			_mm_store_ps(&out.x, _mm_sub_ps(_mm_load_ps(&x), _mm_load_ps(&v2.x)));
			return out;
		}

		Vector4 operator*(const Vector4& v2) const noexcept {
			Vector4 out;
			_mm_store_ps(&out.x, _mm_mul_ps(_mm_load_ps(&x), _mm_load_ps(&v2.x)));
			return out;
		}

		Vector4 operator*(const float n) const noexcept {
			Vector4 out;
			_mm_store_ps(&out.x, _mm_mul_ps(_mm_load_ps(&x), _mm_set1_ps(n)));
			return out;
		}

		Vector4& operator+=(const Vector4& v2) noexcept {
			_mm_store_ps(&x, _mm_add_ps(_mm_load_ps(&x), _mm_load_ps(&v2.x)));
			return *this;
		}

		Vector4& operator-=(const Vector4& v2) noexcept {
			_mm_store_ps(&x, _mm_sub_ps(_mm_load_ps(&x), _mm_load_ps(&v2.x)));
			return *this;
		}

		Vector4& operator*=(const Vector4& v2) noexcept {
			_mm_store_ps(&x, _mm_mul_ps(_mm_load_ps(&x), _mm_load_ps(&v2.x)));
			return *this;
		}

		Vector4& operator*=(const float n) noexcept {
			_mm_store_ps(&x, _mm_mul_ps(_mm_load_ps(&x), _mm_set1_ps(n)));
			return *this;
		}

		bool operator==(const Vector4& v2) const noexcept {
			return _mm_movemask_ps(_mm_cmpeq_ps(_mm_load_ps(&x), _mm_load_ps(&v2.x))) == 0xF;
		}

		bool operator<(const Vector4& v2) const noexcept {
			return _mm_movemask_ps(_mm_cmplt_ps(_mm_load_ps(&x), _mm_load_ps(&v2.x))) == 0xF;
		}

		bool operator>(const Vector4& v2) const noexcept {
			return _mm_movemask_ps(_mm_cmpgt_ps(_mm_load_ps(&x), _mm_load_ps(&v2.x))) == 0xF;
		}

		float& operator[](const unsigned int index) {
			if (index == 0) return x;
			if (index == 1) return y;
			if (index == 2) return z;
			if (index == 3) return w;
			throw std::runtime_error("Index out of range");
		}
		float operator[](const unsigned int index) const {
			if (index == 0) return x;
			if (index == 1) return y;
			if (index == 2) return z;
			if (index == 3) return w;
			throw std::runtime_error("Index out of range");
		}

		void Normalise() noexcept {
			const __m128 v = _mm_load_ps(&x);
			if (const __m128 lenSq = _mm_dp_ps(v, v, 0xFF); _mm_cvtss_f32(lenSq) > 0.0f) {
				_mm_store_ps(&x, _mm_div_ps(v, _mm_sqrt_ps(lenSq)));
			}
		}

		// Truncates components to integers
		void Truncate() noexcept {
			_mm_store_ps(&x, _mm_round_ps(_mm_load_ps(&x), _MM_FROUND_TO_ZERO | _MM_FROUND_NO_EXC));
		}

		[[nodiscard]] float Magnitude() const noexcept {
			const __m128 v = _mm_load_ps(&x);
			return _mm_cvtss_f32(_mm_sqrt_ss(_mm_dp_ps(v, v, 0xF1)));
		}

		[[nodiscard]] float Dot(const Vector4& v2) const noexcept {
			return _mm_cvtss_f32(_mm_dp_ps(_mm_load_ps(&x), _mm_load_ps(&v2.x), 0xF1));
		}

		[[nodiscard]] float Distance(const Vector4& v2) const noexcept {
			const __m128 diff = _mm_sub_ps(_mm_load_ps(&x), _mm_load_ps(&v2.x));
			return _mm_cvtss_f32(_mm_sqrt_ss(_mm_dp_ps(diff, diff, 0xF1)));
		}

		[[nodiscard]] Vector4 Normalised() const noexcept {
			Vector4 copy = *this;
			copy.Normalise();
			return copy;
		}

		// Returns a Vector4 with components truncated to integers
		[[nodiscard]] Vector4 Truncated() const noexcept {
			Vector4 copy = *this;
			copy.Truncate();
			return copy;
		}

		[[nodiscard]] std::string ToString(const PrintFormatArgs fmtArgs = PrintFormatArgs()) const {
			const std::string xStr = fmtArgs.AsInt ? std::to_string(static_cast<int>(x)) : std::to_string(x);
			const std::string yStr = fmtArgs.AsInt ? std::to_string(static_cast<int>(y)) : std::to_string(y);
			const std::string zStr = fmtArgs.AsInt ? std::to_string(static_cast<int>(z)) : std::to_string(z);
			const std::string wStr = fmtArgs.AsInt ? std::to_string(static_cast<int>(w)) : std::to_string(w);
			if (fmtArgs.Pretty) return "x: " + xStr + "\ny: " + yStr + "\nz: " + zStr + "\nw: " + wStr;
			return "{" + xStr + ", " + yStr + ", " + zStr + ", " + wStr + "}";
		}
	};
}
