#pragma once

#include <algorithm>
#include <cassert>
#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <optional>
#include <span>
#include <type_traits>
#include <vector>

//////////////////////////////////////////////////////////////////
// MATH HELPER													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	// Defines a concept that strictly accepts float or double
	template<typename T>
	concept FloatOrDouble = std::same_as<T, float> || std::same_as<T, double>;

	// Contains commonly used precalculated values and math utilities.
	struct MathHelper final {
		MathHelper() = delete;
		MathHelper(const MathHelper&) = delete;
		MathHelper(MathHelper&&) = delete;
		MathHelper& operator=(const MathHelper&) = delete;
		MathHelper& operator=(MathHelper&&) = delete;

		// Represents the mathematical constant e.
		static constexpr double E = 2.7182818284590451;
		// Represents the value of pi.
		static constexpr double PI = 3.1415926535897931;

		// Converts degrees to radians.
		template <FloatOrDouble T>
		[[nodiscard]] static constexpr T ToRadians(T degrees) noexcept {
			return degrees * static_cast<T>(PI / 180.0);
		}

		// Converts radians to degrees.
		template <FloatOrDouble T>
		[[nodiscard]] static constexpr T ToDegrees(T radians) noexcept {
			return radians * static_cast<T>(180.0 / PI);
		}

		// Calculates the absolute value of the difference of two values.
		template <FloatOrDouble T>
		[[nodiscard]] static constexpr T Distance(T value1, T value2) noexcept {
			return Abs(value1 - value2);
		}

		// Returns the lesser of two values.
		template <FloatOrDouble T>
		[[nodiscard]] static constexpr T Min(T value1, T value2) noexcept {
			return (std::min)(value1, value2);
		}

		// Returns the greater of two values.
		template <FloatOrDouble T>
		[[nodiscard]] static constexpr T Max(T value1, T value2) noexcept {
			return (std::max)(value1, value2);
		}

		// Restricts a value to be within a specified range.
		template <typename T>
		[[nodiscard]] static constexpr T Clamp(T value, T min, T max) noexcept {
			value = value > max ? max : value;
			value = value < min ? min : value;
			return value;
		}

		// Linearly interpolates between two values.
		template <typename T1, FloatOrDouble T2>
		[[nodiscard]] static constexpr T2 Lerp(T1 value1, T1 value2, T2 amount) noexcept {
			return std::lerp(static_cast<T2>(value1), static_cast<T2>(value2), amount);
		}

		// Returns the Cartesian coordinate for one axis of a point defined by a triangle and two barycentric coordinates.
		template <typename T>
		[[nodiscard]] static constexpr T Barycentric(T value1, T value2, T value3, T amount1, T amount2) noexcept {
			return value1 + amount1 * (value2 - value1) + amount2 * (value3 - value1);
		}

		// Interpolates between two values using a cubic equation.
		template <typename T>
		[[nodiscard]] static constexpr T SmoothStep(T value1, T value2, T amount) noexcept {
			const auto num = Clamp(amount, T(0.0), T(1.0));
			return Lerp(value1, value2, (num * num * (T(3.0) - T(2.0) * num)));
		}

		// Performs a Catmull-Rom interpolation using the specified positions.
		template <typename T>
		[[nodiscard]] static constexpr T CatmullRom(T value1, T value2, T value3, T value4, T amount) noexcept {
			const auto num1 = amount * amount;
			const auto num2 = amount * num1;
			return (T(0.5) * (T(2.0) * value2 + (-value1 + value3) * amount +
				(T(2.0) * value1 - T(5.0) * value2 + T(4.0) * value3 - value4) * num1 +
				(-value1 + T(3.0) * value2 - T(3.0) * value3 + value4) * num2));
		}

		// Performs a Hermite spline interpolation.
		template <typename T>
		[[nodiscard]] static constexpr T Hermite(T value1, T tangent1, T value2, T tangent2, T amount) noexcept {
			const auto num1 = amount;
			const auto num2 = num1 * num1;
			const auto num3 = num1 * num2;
			const auto num4 = (T(2.0) * num3 - T(3.0) * num2 + T(1.0));
			const auto num5 = (T(-2.0) * num3 + T(3.0) * num2);
			const auto num6 = num3 - T(2.0) * num2 + num1;
			const auto num7 = num3 - num2;
			return value1 * num4 + value2 * num5 + tangent1 * num6 + tangent2 * num7;
		}

		template<FloatOrDouble T>
		[[nodiscard]] static constexpr T Sqrt(T x) noexcept {
			if (std::is_constant_evaluated())
				return internalSqrt(x);
			else
				return std::sqrt(x);
		}

		template<FloatOrDouble T>
		[[nodiscard]] static constexpr T Abs(T x) noexcept {
			if (std::is_constant_evaluated())
				return internalAbs(x);
			else
				return std::abs(x);
		}

		template<FloatOrDouble T>
		[[nodiscard]] static constexpr T Sin(T x) noexcept {
			if (std::is_constant_evaluated())
				return internalSin(x);
			else
				return std::sin(x);
		}

		template<FloatOrDouble T>
		[[nodiscard]] static constexpr T Cos(T x) noexcept {
			if (std::is_constant_evaluated())
				return internalCos(x);
			else
				return std::cos(x);
		}

		template<FloatOrDouble T>
		[[nodiscard]] static constexpr T Tan(T x) noexcept {
			if (std::is_constant_evaluated())
				return internalTan(x);
			else
				return std::tan(x);
		}

		template<FloatOrDouble T>
		[[nodiscard]] static constexpr T Acos(T x) noexcept {
			if (std::is_constant_evaluated())
				return internalAcos(x);
			else
				return std::acos(x);
		}

	private:
		//Replaces an angle-reduction `while` loop with an O(1) reduction, to avoid hitting the compiler's iteration limit for large angles.
		template<typename T>
		static constexpr T reduceAngle(T x) noexcept {
			constexpr T pi = static_cast<T>(PI);
			constexpr T twoPi = static_cast<T>(PI * 2.0);

			x -= static_cast<long long>(x / twoPi) * twoPi;
			if (x > pi)
				x -= twoPi;
			else if (x < -pi)
				x += twoPi;

			return x;
		}

		//It seeks to perform scale normalization, ensuring maximum precision for both float and double types.
		template<typename T>
		static constexpr T internalSqrt(T x) noexcept {
			if (x <= T(0) || x != x)
				return T(0);

			T scale = T(1);
			while (x > T(1)) {
				x *= T(0.25);
				scale *= T(2);
			}
			while (x < T(0.25)) {
				x *= T(4);
				scale *= T(0.5);
			}

			T result = x;
			for (size_t i = 0; i < 10; ++i)
				result = (result + x / result) * T(0.5);

			return result * scale;
		}

		template<typename T>
		static constexpr T internalAbs(T x) noexcept {
			if (x != x)
				return T(0);

			return x < T(0) ? -x : x;
		}

		template<typename T>
		static constexpr T internalSin(T x) noexcept {
			if (x != x)
				return T(0);

			x = reduceAngle(x);

			T term = x;
			T sum = x;
			const T x2 = x * x;

			// Série de Taylor: sin(x) = x - x^3/3! + x^5/5! - ...
			for (size_t i = 1; i <= 10; ++i) {
				term *= -x2 / static_cast<T>((2 * i) * (2 * i + 1));
				sum += term;
			}

			return sum;
		}

		template<typename T>
		static constexpr T internalCos(T x) noexcept {
			if (x != x)
				return T(1.0);

			x = reduceAngle(x);

			T term = T(1.0);
			T sum = T(1.0);
			const T x2 = x * x;

			// Série de Taylor: cos(x) = 1 - x^2/2! + x^4/4! - ...
			for (size_t i = 1; i <= 10; ++i) {
				term *= -x2 / static_cast<T>((2 * i - 1) * (2 * i));
				sum += term;
			}

			return sum;
		}

		template<typename T>
		static constexpr void internalSinCos(T x, T& sinOut, T& cosOut) noexcept {
			if (x != x) {
				sinOut = T(0);
				cosOut = T(1);
				return;
			}

			x = reduceAngle(x);

			const T x2 = x * x;
			T sinTerm = x;
			T cosTerm = T(1);
			T sinSum = x;
			T cosSum = T(1);

			for (size_t i = 1; i <= 10; ++i) {
				sinTerm *= -x2 / static_cast<T>((2 * i) * (2 * i + 1));
				sinSum += sinTerm;

				cosTerm *= -x2 / static_cast<T>((2 * i - 1) * (2 * i));
				cosSum += cosTerm;
			}

			sinOut = sinSum;
			cosOut = cosSum;
		}

		template<typename T>
		static constexpr T internalTan(T x) noexcept {
			T s{}, c{};
			internalSinCos(x, s, c);

			constexpr T epsilon = T(1e-12);

			if (c > -epsilon && c < epsilon)
				return (s >= T(0))
				? std::numeric_limits<T>::infinity()
				: -std::numeric_limits<T>::infinity();

			return s / c;
		}

		template<typename T>
		static constexpr T internalAsinSeries(T y) noexcept {
			const T y2 = y * y;
			T term = y;
			T sum = y;

			for (size_t i = 1; i <= 20; ++i) {
				const auto num = static_cast<T>((2 * i - 1) * (2 * i - 1));
				const auto den = static_cast<T>((2 * i) * (2 * i + 1));
				term *= y2 * (num / den);
				sum += term;
			}

			return sum;
		}

		template<typename T>
		static constexpr T internalAcos(T x) noexcept {
			if (x != x || x >= T(1))
				return T(0);
			if (x <= T(-1))
				return static_cast<T>(PI);

			const bool isNegative = x < T(0);
			const T ax = isNegative ? -x : x;
			constexpr T halfPi = static_cast<T>(PI * 0.5);

			T result{};
			if (ax > T(0.5)) {
				const T y = internalSqrt((T(1) - ax) * T(0.5));
				result = T(2) * internalAsinSeries(y);
			}
			else {
				result = halfPi - internalAsinSeries(ax);
			}

			return isNegative ? (static_cast<T>(PI) - result) : result;
		}
	};
}

//////////////////////////////////////////////////////////////////
// MATH TYPES													//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct Matrix;
	struct Quaternion;

	//////////////////////////////////////////////////////////////////
	// POINT														//
	//////////////////////////////////////////////////////////////////

	// Defines a point in 2D space.
	struct Point final {
		// Specifies the x-coordinate of the point.
		int32_t X{ 0 };
		// Specifies the y-coordinate of the point.
		int32_t Y{ 0 };

		// Initializes a new instance of Point.
		constexpr Point() noexcept = default;
		// Initializes a new instance of Point.
		constexpr Point(int32_t X, int32_t Y) noexcept : X(X), Y(Y) {}

		// Returns the point (0,0).
		[[nodiscard]] static constexpr Point Zero() noexcept { return {}; }

		[[nodiscard]] constexpr bool operator==(const Point& other) const noexcept = default;
	};

	//////////////////////////////////////////////////////////////////
	// RECTANGLE													//
	//////////////////////////////////////////////////////////////////

	// Defines a rectangle.
	struct Rectangle {
		// Specifies the x-coordinate of the rectangle.
		int32_t X{ 0 };
		// Specifies the y-coordinate of the rectangle.
		int32_t Y{ 0 };
		// Specifies the width of the rectangle.
		int32_t Width{ 0 };
		// Specifies the height of the rectangle.
		int32_t Height{ 0 };

		// Initializes a new instance of Rectangle.
		constexpr Rectangle() noexcept = default;
		// Initializes a new instance of Rectangle.
		constexpr Rectangle(int32_t X, int32_t Y, int32_t Width, int32_t Height) noexcept :
			X(X), Y(Y), Width(Width), Height(Height) {}

		[[nodiscard]] constexpr bool operator==(const Rectangle& other) const noexcept = default;

		// Returns the x-coordinate of the left side of the rectangle.
		[[nodiscard]] constexpr int32_t Left() const noexcept { return X; }
		// Returns the x-coordinate of the right side of the rectangle.
		[[nodiscard]] constexpr int32_t Right() const noexcept { return X + Width; }
		// Returns the y-coordinate of the top of the rectangle.
		[[nodiscard]] constexpr int32_t Top() const noexcept { return Y; }
		// Returns the y-coordinate of the bottom of the rectangle.
		[[nodiscard]] constexpr int32_t Bottom() const noexcept { return Y + Height; }
		// Gets the upper-left value of the Rectangle.
		[[nodiscard]] constexpr Point Location() const noexcept { return { X, Y }; }
		// Sets the upper-left value of the Rectangle.
		constexpr void Location(Point p) noexcept {
			X = p.X;
			Y = p.Y;
		}
		// Gets the width and height values of the Rectangle.
		[[nodiscard]] constexpr Point Size() const noexcept { return { Width, Height }; }

		// Sets the width and height values of the Rectangle.
		constexpr void Size(Point p) noexcept {
			Width = p.X;
			Height = p.Y;
		}

		// Gets the Point that specifies the center of the rectangle.
		[[nodiscard]] constexpr Point Center() const noexcept { return { X + Width / 2, Y + Height / 2 }; }
		// Returns a Rectangle with all of its values set to zero.
		[[nodiscard]] constexpr static Rectangle Empty() noexcept { return {}; }
		// Gets a value that indicates whether the Rectangle is empty.
		[[nodiscard]] constexpr bool IsEmpty() const noexcept { return Width == 0 && Height == 0 && X == 0 && Y == 0; }

		// Changes the position of the Rectangle.
		constexpr void Offset(Point amount) noexcept {
			X += amount.X;
			Y += amount.Y;
		}

		// Changes the position of the Rectangle.
		constexpr void Offset(int32_t x, int32_t y) noexcept {
			X += x;
			Y += y;
		}

		// Pushes the edges of the Rectangle out by the horizontal and vertical values specified.
		constexpr void Inflate(int32_t horizontalAmount, int32_t verticalAmount) noexcept {
			X -= horizontalAmount;
			Y -= verticalAmount;
			Width += horizontalAmount * 2;
			Height += verticalAmount * 2;
		}

		// Determines whether this Rectangle contains a specified point.
		[[nodiscard]] constexpr bool Contains(int32_t x, int32_t y) const noexcept {
			return X <= x && x < X + Width && Y <= y && y < Y + Height;
		}

		// Determines whether this Rectangle contains a specified point.
		[[nodiscard]] constexpr bool Contains(Point value) const noexcept {
			return X <= value.X && value.X < X + Width && Y <= value.Y && value.Y < Y + Height;
		}

		// Determines whether this Rectangle contains a specified Rectangle.
		[[nodiscard]] constexpr bool Contains(Rectangle value) const noexcept {
			return X <= value.X && value.X + value.Width <= X + Width && Y <= value.Y && value.Y + value.Height <= Y + Height;
		}

		// Determines whether a specified Rectangle intersects with this Rectangle.
		[[nodiscard]] constexpr bool Intersects(Rectangle value) const noexcept {
			return value.X < X + Width && X < value.X + value.Width && value.Y < Y + Height && Y < value.Y + value.Height;
		}

		// Creates a Rectangle defining the area where one rectangle overlaps another rectangle.
		[[nodiscard]] constexpr static Rectangle Intersect(Rectangle value1, Rectangle value2) noexcept {
			const auto num1 = value1.Right();
			const auto num2 = value2.Right();
			const auto num3 = value1.Bottom();
			const auto num4 = value2.Bottom();
			const auto num5 = value1.X > value2.X ? value1.X : value2.X;
			const auto num6 = value1.Y > value2.Y ? value1.Y : value2.Y;
			const auto num7 = num1 < num2 ? num1 : num2;
			const auto num8 = num3 < num4 ? num3 : num4;

			Rectangle rectangle{};

			if (num7 > num5 && num8 > num6) {
				rectangle.X = num5;
				rectangle.Y = num6;
				rectangle.Width = num7 - num5;
				rectangle.Height = num8 - num6;
			}

			return rectangle;
		}

		// Creates a new Rectangle that exactly contains two other rectangles.
		[[nodiscard]] constexpr static Rectangle Union(Rectangle value1, Rectangle value2) noexcept {
			const auto num1 = value1.Right();
			const auto num2 = value2.Right();
			const auto num3 = value1.Bottom();
			const auto num4 = value2.Bottom();
			const auto num5 = value1.X < value2.X ? value1.X : value2.X;
			const auto num6 = value1.Y < value2.Y ? value1.Y : value2.Y;
			const auto num7 = num1 > num2 ? num1 : num2;
			const auto num8 = num3 > num4 ? num3 : num4;

			Rectangle rectangle;
			rectangle.X = num5;
			rectangle.Y = num6;
			rectangle.Width = num7 - num5;
			rectangle.Height = num8 - num6;

			return rectangle;
		}
	};

	//////////////////////////////////////////////////////////////////
	// VECTOR2														//
	//////////////////////////////////////////////////////////////////

	// Defines a vector with two components.
	struct Vector2 final {
		// Gets or sets the x-component of the vector.
		float X{ 0 };
		// Gets or sets the y-component of the vector.
		float Y{ 0 };

		// Initializes a new instance of Vector2.
		constexpr Vector2() noexcept = default;
		// Initializes a new instance of Vector2.
		constexpr Vector2(float value) noexcept : X(value), Y(value) {}
		// Initializes a new instance of Vector2.
		constexpr Vector2(float X, float Y) noexcept : X(X), Y(Y) {}
		// Initializes a new instance of Vector2.
		constexpr Vector2(Point const& p) noexcept : X(static_cast<float>(p.X)), Y(static_cast<float>(p.Y)) {}

		// Returns a Vector2 with all of its components set to zero.
		[[nodiscard]] static constexpr Vector2 Zero() noexcept { return {}; }
		// Returns a Vector2 with both of its components set to one.
		[[nodiscard]] static constexpr Vector2 One() noexcept { return { 1.0f }; }
		// Returns the unit vector for the x-axis.
		[[nodiscard]] static constexpr Vector2 UnitX() noexcept { return { 1.0f, 0.0f }; }
		// Returns the unit vector for the y-axis.
		[[nodiscard]] static constexpr Vector2 UnitY() noexcept { return { 0.0f, 1.0f }; }

		// Calculates the length of the vector.
		[[nodiscard]] constexpr float Length() const noexcept { return MathHelper::Sqrt(LengthSquared()); }

		// Calculates the length of the vector squared.
		[[nodiscard]] constexpr float LengthSquared() const noexcept { return (X * X + Y * Y); }

		// Calculates the distance between two vectors.
		[[nodiscard]] static constexpr float Distance(Vector2 value1, Vector2 value2) noexcept {
			return MathHelper::Sqrt(DistanceSquared(value1, value2));
		}

		// Calculates the distance between two vectors squared.
		[[nodiscard]] static constexpr float DistanceSquared(Vector2 value1, Vector2 value2) noexcept {
			const auto x = value1.X - value2.X;
			const auto y = value1.Y - value2.Y;
			return x * x + y * y;
		}

		// Calculates the dot product of two vectors.
		[[nodiscard]] static constexpr float Dot(Vector2 value1, Vector2 value2) noexcept {
			return value1.X * value2.X + value1.Y * value2.Y;
		}

		// Creates a unit vector from the specified vector.
		constexpr void Normalize() noexcept {
			const auto len = Length();
			if (len > 0.0f) {
				const auto inv = 1.0f / len;
				X *= inv;
				Y *= inv;
			}
		}

		// Creates a unit vector from the specified vector.
		[[nodiscard]] static constexpr Vector2 Normalize(Vector2 value) noexcept {
			value.Normalize();
			return value;
		}

		// Determines the reflect vector of the given vector and normal.
		[[nodiscard]] static constexpr Vector2 Reflect(Vector2 vector, Vector2 normal) noexcept {
			const auto num = vector.X * normal.X + vector.Y * normal.Y;
			return { vector.X - 2.0f * num * normal.X, vector.Y - 2.0f * num * normal.Y };
		}

		// Returns a vector that contains the lowest value from each matching pair of components.
		[[nodiscard]] static constexpr Vector2 Min(Vector2 value1, Vector2 value2) noexcept {
			return {
				value1.X < value2.X ? value1.X : value2.X,
				value1.Y < value2.Y ? value1.Y : value2.Y
			};
		}

		// Returns a vector that contains the highest value from each matching pair of components.
		[[nodiscard]] static constexpr Vector2 Max(Vector2 value1, Vector2 value2) noexcept {
			return {
				value1.X > value2.X ? value1.X : value2.X,
				value1.Y > value2.Y ? value1.Y : value2.Y
			};
		}

		// Restricts a value to be within a specified range.
		[[nodiscard]] static constexpr Vector2 Clamp(Vector2 value1, Vector2 min, Vector2 max) noexcept {
			const auto maxX = value1.X > max.X ? max.X : value1.X;
			const auto x = maxX < min.X ? min.X : maxX;
			const auto maxY = value1.Y > max.Y ? max.Y : value1.Y;
			const auto y = maxY < min.Y ? min.Y : maxY;

			return { x, y };
		}

		// Performs a linear interpolation between two vectors.
		[[nodiscard]] static constexpr Vector2 Lerp(Vector2 value1, Vector2 value2, float amount) noexcept {
			return {
				value1.X + (value2.X - value1.X) * amount,
				value1.Y + (value2.Y - value1.Y) * amount
			};
		}

		// Returns a Vector2 containing the 2D Cartesian coordinates of a point specified in 2D barycentric coordinates.
		[[nodiscard]] static constexpr Vector2 Barycentric(Vector2 value1, Vector2 value2, Vector2 value3, float amount1, float amount2) noexcept {
			return {
				value1.X + amount1 * (value2.X - value1.X) + amount2 * (value3.X - value1.X),
				value1.Y + amount1 * (value2.Y - value1.Y) + amount2 * (value3.Y - value1.Y)
			};
		}

		// Interpolates between two values using a cubic equation.
		[[nodiscard]] static constexpr Vector2 SmoothStep(Vector2 value1, Vector2 value2, float amount) noexcept {
			amount = amount > 1.0f ? 1.0f : (amount < 0.0f ? 0.0f : amount);
			amount = amount * amount * (3.0f - 2.0f * amount);

			return {
				value1.X + (value2.X - value1.X) * amount,
				value1.Y + (value2.Y - value1.Y) * amount
			};
		}

		// Performs a Catmull-Rom interpolation using the specified positions.
		[[nodiscard]] static constexpr Vector2 CatmullRom(Vector2 value1, Vector2 value2, Vector2 value3, Vector2 value4, float amount) noexcept {
			const auto am2 = amount * amount;
			const auto am3 = amount * am2;
			return {
				0.5f * (2.0f * value2.X + (-value1.X + value3.X) * amount + (2.0f * value1.X - 5.0f * value2.X + 4.0f * value3.X - value4.X) * am2 + (-value1.X + 3.0f * value2.X - 3.0f * value3.X + value4.X) * am3),
				0.5f * (2.0f * value2.Y + (-value1.Y + value3.Y) * amount + (2.0f * value1.Y - 5.0f * value2.Y + 4.0f * value3.Y - value4.Y) * am2 + (-value1.Y + 3.0f * value2.Y - 3.0f * value3.Y + value4.Y) * am3)
			};
		}

		// Performs a Hermite spline interpolation.
		[[nodiscard]] static constexpr Vector2 Hermite(Vector2 value1, Vector2 tangent1, Vector2 value2, Vector2 tangent2, float amount) noexcept {
			const auto am2 = amount * amount;
			const auto am3 = amount * am2;
			const auto num3 = (2.0f * am3 - 3.0f * am2 + 1.0f);
			const auto num4 = (-2.0f * am3 + 3.0f * am2);
			const auto num5 = am3 - 2.0f * am2 + amount;
			const auto am4 = am3 - am2;

			return {
				value1.X * num3 + value2.X * num4 + tangent1.X * num5 + tangent2.X * am4,
				value1.Y * num3 + value2.Y * num4 + tangent1.Y * num5 + tangent2.Y * am4
			};
		}

		// Transforms the vector (x, y, 0, 1) by the specified matrix.
		[[nodiscard]] static constexpr Vector2 Transform(Vector2 position, Matrix const& matrix) noexcept;
		// Transforms a 2D vector normal by a matrix.
		[[nodiscard]] static constexpr Vector2 TransformNormal(Vector2 normal, Matrix const& matrix) noexcept;
		// Transforms a single Vector2 by a specified Quaternion rotation.
		[[nodiscard]] static constexpr Vector2 Transform(Vector2 value, Quaternion rotation) noexcept;

		static constexpr void Transform(
			std::span<const Vector2> sourceArray,
			const Matrix& matrix,
			std::span<Vector2> destinationArray) noexcept;

		static constexpr void Transform(
			std::span<const Vector2> sourceArray,
			std::size_t sourceIndex,
			Matrix const& matrix,
			std::span<Vector2> destinationArray,
			std::size_t destinationIndex,
			std::size_t length) noexcept;

		static constexpr void TransformNormal(
			std::span<const Vector2> sourceArray,
			const Matrix& matrix,
			std::span<Vector2> destinationArray) noexcept;

		static constexpr void TransformNormal(
			std::span<const Vector2> sourceArray,
			std::size_t sourceIndex,
			const Matrix& matrix,
			std::span<Vector2> destinationArray,
			std::size_t destinationIndex,
			std::size_t length) noexcept;

		static constexpr void Transform(
			std::span<const Vector2> sourceArray,
			const Quaternion& rotation,
			std::span<Vector2> destinationArray) noexcept;

		static constexpr void Transform(
			std::span<const Vector2> sourceArray,
			std::size_t sourceIndex,
			const Quaternion& rotation,
			std::span<Vector2> destinationArray,
			std::size_t destinationIndex,
			std::size_t length) noexcept;

		// Returns a vector pointing in the opposite direction.
		[[nodiscard]] static constexpr Vector2 Negate(Vector2 value) noexcept {
			return { -value.X, -value.Y };
		}

		// Adds two vectors.
		[[nodiscard]] static constexpr Vector2 Add(Vector2 value1, Vector2 value2) noexcept {
			return { value1.X + value2.X, value1.Y + value2.Y };
		}

		// Subtracts a vector from a vector.
		[[nodiscard]] static constexpr Vector2 Subtract(Vector2 value1, Vector2 value2) noexcept {
			return { value1.X - value2.X, value1.Y - value2.Y };
		}

		// Multiplies a vector by another vector.
		[[nodiscard]] static constexpr Vector2 Multiply(Vector2 value1, Vector2 value2) noexcept {
			return { value1.X * value2.X, value1.Y * value2.Y };
		}

		// Multiplies a vector by a scalar.
		[[nodiscard]] static constexpr Vector2 Multiply(Vector2 value1, float scaleFactor) noexcept {
			return { value1.X * scaleFactor, value1.Y * scaleFactor };
		}

		// Divides a vector by another vector.
		[[nodiscard]] static constexpr Vector2 Divide(Vector2 value1, Vector2 value2) noexcept {
			return { value1.X / value2.X, value1.Y / value2.Y };
		}

		// Divides a vector by a scalar.
		[[nodiscard]] static constexpr Vector2 Divide(Vector2 value1, float divider) noexcept {
			const auto inv = 1.0f / divider;
			return { value1.X * inv, value1.Y * inv };
		}

		[[nodiscard]] constexpr Vector2 operator-() const noexcept {
			return Negate(*this);
		}

		constexpr Vector2& operator+=(Vector2 other) noexcept {
			X += other.X;
			Y += other.Y;
			return *this;
		}

		constexpr Vector2& operator-=(Vector2 other) noexcept {
			X -= other.X;
			Y -= other.Y;
			return *this;
		}

		constexpr Vector2& operator*=(Vector2 other) noexcept {
			X *= other.X;
			Y *= other.Y;
			return *this;
		}

		constexpr Vector2& operator*=(float factor) noexcept {
			X *= factor;
			Y *= factor;
			return *this;
		}

		constexpr Vector2& operator/=(Vector2 other) noexcept {
			X /= other.X;
			Y /= other.Y;
			return *this;
		}

		constexpr Vector2& operator/=(float divider) noexcept {
			const auto inv = 1.0f / divider;
			X *= inv;
			Y *= inv;
			return *this;
		}

		[[nodiscard]] friend constexpr Vector2 operator+(Vector2 value1, Vector2 value2) noexcept {
			return Vector2::Add(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector2 operator-(Vector2 value1, Vector2 value2) noexcept {
			return Vector2::Subtract(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector2 operator*(Vector2 value1, Vector2 value2) noexcept {
			return Vector2::Multiply(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector2 operator/(Vector2 value1, Vector2 value2) noexcept {
			return Vector2::Divide(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector2 operator*(Vector2 value1, float factor) noexcept {
			return Vector2::Multiply(value1, factor);
		}

		[[nodiscard]] friend constexpr Vector2 operator/(Vector2 value1, float divider) noexcept {
			return Vector2::Divide(value1, divider);
		}

		[[nodiscard]] friend constexpr Vector2 operator*(float factor, Vector2 value1) noexcept {
			return Vector2::Multiply(value1, factor);
		}

		[[nodiscard]] friend constexpr Vector2 operator/(float scalar, Vector2 value1) noexcept {
			return { scalar / value1.X, scalar / value1.Y };
		}

		[[nodiscard]] constexpr bool operator==(const Vector2& other) const noexcept = default;
	};

	//////////////////////////////////////////////////////////////////
	// VECTOR3														//
	//////////////////////////////////////////////////////////////////

	// Defines a vector with three components.
	struct Vector3 final {
		// Gets or sets the x-component of the vector.
		float X{ 0 };
		// Gets or sets the y-component of the vector.
		float Y{ 0 };
		// Gets or sets the z-component of the vector.
		float Z{ 0 };

		// Initializes a new instance of Vector3.
		constexpr Vector3() noexcept = default;
		// Initializes a new instance of Vector3.
		constexpr Vector3(float value) noexcept : X(value), Y(value), Z(value) {}
		// Initializes a new instance of Vector3.
		constexpr Vector3(float X, float Y, float Z) noexcept : X(X), Y(Y), Z(Z) {}
		// Initializes a new instance of Vector3.
		constexpr Vector3(Vector2 value, float z) noexcept : X(value.X), Y(value.Y), Z(z) {}

		// Returns a Vector3 with all of its components set to zero.
		[[nodiscard]] static constexpr Vector3 Zero() noexcept { return {}; }
		// Returns a Vector3 with all of its components set to one.
		[[nodiscard]] static constexpr Vector3 One() noexcept { return { 1.0f }; }
		// Returns the x unit Vector3 (1, 0, 0).
		[[nodiscard]] static constexpr Vector3 UnitX() noexcept { return { 1.0f, 0.0f, 0.0f }; }
		// Returns the y unit Vector3 (0, 1, 0).
		[[nodiscard]] static constexpr Vector3 UnitY() noexcept { return { 0.0f, 1.0f, 0.0f }; }
		// Returns the z unit Vector3 (0, 0, 1).
		[[nodiscard]] static constexpr Vector3 UnitZ() noexcept { return { 0.0f, 0.0f, 1.0f }; }
		// Returns a unit vector designating up (0, 1, 0).
		[[nodiscard]] static constexpr Vector3 Up() noexcept { return UnitY(); }
		// Returns a unit Vector3 designating down (0, -1, 0).
		[[nodiscard]] static constexpr Vector3 Down() noexcept { return -UnitY(); }
		// Returns a unit Vector3 pointing to the right (1, 0, 0).
		[[nodiscard]] static constexpr Vector3 Right() noexcept { return UnitX(); }
		// Returns a unit Vector3 designating left (-1, 0, 0).
		[[nodiscard]] static constexpr Vector3 Left() noexcept { return -UnitX(); }
		// Returns a unit Vector3 designating forward in a right-handed coordinate system (0, 0, -1).
		[[nodiscard]] static constexpr Vector3 Forward() noexcept { return -UnitZ(); }
		// Returns a unit Vector3 designating backward in a right-handed coordinate system (0, 0, 1).
		[[nodiscard]] static constexpr Vector3 Backward() noexcept { return UnitZ(); }

		// Calculates the length of the vector.
		[[nodiscard]] constexpr float Length() const noexcept { return MathHelper::Sqrt(LengthSquared()); }
		// Calculates the length of the vector squared.
		[[nodiscard]] constexpr float LengthSquared() const noexcept { return (X * X + Y * Y + Z * Z); }
		// Calculates the distance between two vectors.
		[[nodiscard]] static constexpr float Distance(Vector3 value1, Vector3 value2) noexcept {
			return MathHelper::Sqrt(DistanceSquared(value1, value2));
		}
		// Calculates the distance between two vectors squared.
		[[nodiscard]] static constexpr float DistanceSquared(Vector3 value1, Vector3 value2) noexcept {
			const auto x = value1.X - value2.X;
			const auto y = value1.Y - value2.Y;
			const auto z = value1.Z - value2.Z;
			return x * x + y * y + z * z;
		}
		// Calculates the dot product of two vectors.
		[[nodiscard]] static constexpr float Dot(Vector3 vector1, Vector3 vector2) noexcept {
			return vector1.X * vector2.X + vector1.Y * vector2.Y + vector1.Z * vector2.Z;
		}

		// Creates a unit vector from the specified vector.
		constexpr void Normalize() noexcept {
			const auto len = Length();
			if (len > 0.0f) {
				const auto inv = 1.0f / len;
				X *= inv;
				Y *= inv;
				Z *= inv;
			}
		}

		// Creates a unit vector from the specified vector.
		[[nodiscard]] static constexpr Vector3 Normalize(Vector3 value) noexcept {
			value.Normalize();
			return value;
		}

		// Calculates the cross product of two vectors.
		[[nodiscard]] static constexpr Vector3 Cross(Vector3 vector1, Vector3 vector2) noexcept {
			return {
				vector1.Y * vector2.Z - vector1.Z * vector2.Y,
				vector1.Z * vector2.X - vector1.X * vector2.Z,
				vector1.X * vector2.Y - vector1.Y * vector2.X
			};
		}

		// Returns the reflection of a vector off a surface that has the specified normal.
		[[nodiscard]] static constexpr Vector3 Reflect(Vector3 vector, Vector3 normal) noexcept {
			const auto num = vector.X * normal.X + vector.Y * normal.Y + vector.Z * normal.Z;
			return {
				vector.X - 2.0f * num * normal.X,
				vector.Y - 2.0f * num * normal.Y,
				vector.Z - 2.0f * num * normal.Z
			};
		}

		// Returns a vector that contains the lowest value from each matching pair of components.
		[[nodiscard]] static constexpr Vector3 Min(Vector3 value1, Vector3 value2) noexcept {
			return {
				value1.X < value2.X ? value1.X : value2.X,
				value1.Y < value2.Y ? value1.Y : value2.Y,
				value1.Z < value2.Z ? value1.Z : value2.Z
			};
		}

		// Returns a vector that contains the highest value from each matching pair of components.
		[[nodiscard]] static constexpr Vector3 Max(Vector3 value1, Vector3 value2) noexcept {
			return {
				value1.X > value2.X ? value1.X : value2.X,
				value1.Y > value2.Y ? value1.Y : value2.Y,
				value1.Z > value2.Z ? value1.Z : value2.Z
			};
		}

		// Restricts a value to be within a specified range.
		[[nodiscard]] static constexpr Vector3 Clamp(Vector3 value1, Vector3 min, Vector3 max) noexcept {
			const auto x = value1.X > max.X ? max.X : value1.X;
			const auto cx = x < min.X ? min.X : x;
			const auto y = value1.Y > max.Y ? max.Y : value1.Y;
			const auto cy = y < min.Y ? min.Y : y;
			const auto z = value1.Z > max.Z ? max.Z : value1.Z;
			const auto cz = z < min.Z ? min.Z : z;

			return { cx, cy, cz };
		}

		// Performs a linear interpolation between two vectors.
		[[nodiscard]] static constexpr Vector3 Lerp(Vector3 value1, Vector3 value2, float amount) noexcept {
			return {
				value1.X + (value2.X - value1.X) * amount,
				value1.Y + (value2.Y - value1.Y) * amount,
				value1.Z + (value2.Z - value1.Z) * amount
			};
		}

		// Returns a Vector3 containing the 3D Cartesian coordinates of a point specified in Barycentric coordinates.
		[[nodiscard]] static constexpr Vector3 Barycentric(Vector3 value1, Vector3 value2, Vector3 value3, float amount1, float amount2) noexcept {
			return {
				value1.X + amount1 * (value2.X - value1.X) + amount2 * (value3.X - value1.X),
				value1.Y + amount1 * (value2.Y - value1.Y) + amount2 * (value3.Y - value1.Y),
				value1.Z + amount1 * (value2.Z - value1.Z) + amount2 * (value3.Z - value1.Z)
			};
		}

		// Interpolates between two values using a cubic equation.
		[[nodiscard]] static constexpr Vector3 SmoothStep(Vector3 value1, Vector3 value2, float amount) noexcept {
			amount = amount > 1.0f ? 1.0f : (amount < 0.0f ? 0.0f : amount);
			amount = amount * amount * (3.0f - 2.0f * amount);
			return {
				value1.X + (value2.X - value1.X) * amount,
				value1.Y + (value2.Y - value1.Y) * amount,
				value1.Z + (value2.Z - value1.Z) * amount
			};
		}

		// Performs a Catmull-Rom interpolation using the specified positions.
		[[nodiscard]] static constexpr Vector3 CatmullRom(Vector3 value1, Vector3 value2, Vector3 value3, Vector3 value4, float amount) noexcept {
			const auto num1 = amount * amount;
			const auto num2 = amount * num1;
			return {
				0.5f * (2.0f * value2.X + (-value1.X + value3.X) * amount + (2.0f * value1.X - 5.0f * value2.X + 4.0f * value3.X - value4.X) * num1 + (-value1.X + 3.0f * value2.X - 3.0f * value3.X + value4.X) * num2),
				0.5f * (2.0f * value2.Y + (-value1.Y + value3.Y) * amount + (2.0f * value1.Y - 5.0f * value2.Y + 4.0f * value3.Y - value4.Y) * num1 + (-value1.Y + 3.0f * value2.Y - 3.0f * value3.Y + value4.Y) * num2),
				0.5f * (2.0f * value2.Z + (-value1.Z + value3.Z) * amount + (2.0f * value1.Z - 5.0f * value2.Z + 4.0f * value3.Z - value4.Z) * num1 + (-value1.Z + 3.0f * value2.Z - 3.0f * value3.Z + value4.Z) * num2)
			};
		}

		// Performs a Hermite spline interpolation.
		[[nodiscard]] static constexpr Vector3 Hermite(Vector3 value1, Vector3 tangent1, Vector3 value2, Vector3 tangent2, float amount) noexcept {
			const auto num1 = amount * amount;
			const auto num2 = amount * num1;
			const auto num3 = 2.0f * num2 - 3.0f * num1 + 1.0f;
			const auto num4 = -2.0f * num2 + 3.0f * num1;
			const auto num5 = num2 - 2.0f * num1 + amount;
			const auto num6 = num2 - num1;
			return {
				value1.X * num3 + value2.X * num4 + tangent1.X * num5 + tangent2.X * num6,
				value1.Y * num3 + value2.Y * num4 + tangent1.Y * num5 + tangent2.Y * num6,
				value1.Z * num3 + value2.Z * num4 + tangent1.Z * num5 + tangent2.Z * num6
			};
		}

		// Transforms a 3D vector by the given matrix.
		[[nodiscard]] static constexpr Vector3 Transform(Vector3 position, Matrix const& matrix) noexcept;
		// Transforms a 3D vector normal by a matrix.
		[[nodiscard]] static constexpr Vector3 TransformNormal(Vector3 normal, Matrix const& matrix) noexcept;
		// Transforms a Vector3 by a specified Quaternion rotation.
		[[nodiscard]] static constexpr Vector3 Transform(Vector3 value, Quaternion rotation) noexcept;

		static constexpr void Transform(
			std::span<const Vector3> sourceArray,
			const Matrix& matrix,
			std::span<Vector3> destinationArray) noexcept;

		static constexpr void Transform(
			std::span<const Vector3> sourceArray,
			std::size_t sourceIndex,
			const Matrix& matrix,
			std::span<Vector3> destinationArray,
			std::size_t destinationIndex,
			std::size_t length) noexcept;

		static constexpr void TransformNormal(
			std::span<const Vector3> sourceArray,
			const Matrix& matrix,
			std::span<Vector3> destinationArray) noexcept;

		static constexpr void TransformNormal(
			std::span<const Vector3> sourceArray,
			std::size_t sourceIndex,
			const Matrix& matrix,
			std::span<Vector3> destinationArray,
			std::size_t destinationIndex,
			std::size_t length) noexcept;

		static constexpr void Transform(
			std::span<const Vector3> sourceArray,
			const Quaternion& rotation,
			std::span<Vector3> destinationArray) noexcept;

		static constexpr void Transform(
			std::span<const Vector3> sourceArray,
			std::size_t sourceIndex,
			const Quaternion& rotation,
			std::span<Vector3> destinationArray,
			std::size_t destinationIndex,
			std::size_t length) noexcept;

		// Returns a vector pointing in the opposite direction.
		[[nodiscard]] static constexpr Vector3 Negate(Vector3 value) noexcept {
			return { -value.X, -value.Y, -value.Z };
		}

		// Adds two vectors.
		[[nodiscard]] static constexpr Vector3 Add(Vector3 value1, Vector3 value2) noexcept {
			return { value1.X + value2.X, value1.Y + value2.Y, value1.Z + value2.Z };
		}

		// Subtracts a vector from a vector.
		[[nodiscard]] static constexpr Vector3 Subtract(Vector3 value1, Vector3 value2) noexcept {
			return { value1.X - value2.X, value1.Y - value2.Y, value1.Z - value2.Z };
		}

		// Multiplies a vector by another vector.
		[[nodiscard]] static constexpr Vector3 Multiply(Vector3 value1, Vector3 value2) noexcept {
			return { value1.X * value2.X, value1.Y * value2.Y, value1.Z * value2.Z };
		}

		// Multiplies a vector by a scalar.
		[[nodiscard]] static constexpr Vector3 Multiply(Vector3 value1, float scaleFactor) noexcept {
			return { value1.X * scaleFactor, value1.Y * scaleFactor, value1.Z * scaleFactor };
		}

		// Divides a vector by another vector.
		[[nodiscard]] static constexpr Vector3 Divide(Vector3 value1, Vector3 value2) noexcept {
			return { value1.X / value2.X, value1.Y / value2.Y, value1.Z / value2.Z };
		}

		// Divides a vector by a scalar.
		[[nodiscard]] static constexpr Vector3 Divide(Vector3 value1, float divider) noexcept {
			const auto inv = 1.0f / divider;
			return { value1.X * inv, value1.Y * inv, value1.Z * inv };
		}

		[[nodiscard]] constexpr Vector3 operator-() const noexcept {
			return Vector3::Negate(*this);
		}

		constexpr Vector3& operator+=(Vector3 other) noexcept {
			X += other.X;
			Y += other.Y;
			Z += other.Z;
			return *this;
		}

		constexpr Vector3& operator-=(Vector3 other) noexcept {
			X -= other.X;
			Y -= other.Y;
			Z -= other.Z;
			return *this;
		}

		constexpr Vector3& operator*=(Vector3 other) noexcept {
			X *= other.X;
			Y *= other.Y;
			Z *= other.Z;
			return *this;
		}

		constexpr Vector3& operator*=(float factor) noexcept {
			X *= factor;
			Y *= factor;
			Z *= factor;
			return *this;
		}

		constexpr Vector3& operator/=(Vector3 other) noexcept {
			X /= other.X;
			Y /= other.Y;
			Z /= other.Z;
			return *this;
		}

		constexpr Vector3& operator/=(float divider) noexcept {
			const auto inv = 1.0f / divider;
			X *= inv;
			Y *= inv;
			Z *= inv;
			return *this;
		}

		[[nodiscard]] friend constexpr Vector3 operator+(Vector3 value1, Vector3 value2) noexcept {
			return Vector3::Add(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector3 operator-(Vector3 value1, Vector3 value2) noexcept {
			return Vector3::Subtract(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector3 operator*(Vector3 value1, Vector3 value2) noexcept {
			return Vector3::Multiply(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector3 operator*(Vector3 value, float factor) noexcept {
			return Vector3::Multiply(value, factor);
		}

		[[nodiscard]] friend constexpr Vector3 operator*(float factor, Vector3 value) noexcept {
			return Vector3::Multiply(value, factor);
		}

		[[nodiscard]] friend constexpr Vector3 operator/(Vector3 value1, Vector3 value2) noexcept {
			return Vector3::Divide(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector3 operator/(Vector3 value, float divider) noexcept {
			return Vector3::Divide(value, divider);
		}

		[[nodiscard]] friend constexpr Vector3 operator/(float scalar, Vector3 value) noexcept {
			return { scalar / value.X, scalar / value.Y, scalar / value.Z };
		}

		[[nodiscard]] constexpr bool operator==(const Vector3& other) const noexcept = default;
	};

	//////////////////////////////////////////////////////////////////
	// VECTOR4														//
	//////////////////////////////////////////////////////////////////

	// Defines a vector with four components.
	struct Vector4 final {
		// Gets or sets the x-component of the vector.
		float X{ 0 };
		// Gets or sets the y-component of the vector.
		float Y{ 0 };
		// Gets or sets the z-component of the vector.
		float Z{ 0 };
		// Gets or sets the w-component of the vector.
		float W{ 0 };

		// Initializes a new instance of Vector4.
		constexpr Vector4() noexcept = default;
		// Initializes a new instance of Vector4.
		constexpr Vector4(float value) noexcept : X(value), Y(value), Z(value), W(value) {}
		// Initializes a new instance of Vector4.
		constexpr Vector4(float X, float Y, float Z, float W) noexcept : X(X), Y(Y), Z(Z), W(W) {}
		// Initializes a new instance of Vector4.
		constexpr Vector4(Vector2 value, float Z, float W) noexcept : X(value.X), Y(value.Y), Z(Z), W(W) {}
		// Initializes a new instance of Vector4.
		constexpr Vector4(Vector3 value, float W) noexcept : X(value.X), Y(value.Y), Z(value.Z), W(W) {}

		// Returns a Vector4 with all of its components set to zero.
		[[nodiscard]] static constexpr Vector4 Zero() noexcept { return {}; }
		// Returns a Vector4 with all of its components set to one.
		[[nodiscard]] static constexpr Vector4 One() noexcept { return { 1.0f }; }
		// Returns the Vector4 (1, 0, 0, 0).
		[[nodiscard]] static constexpr Vector4 UnitX() noexcept { return { 1.0f, 0.0f, 0.0f, 0.0f }; }
		// Returns the Vector4 (0, 1, 0, 0).
		[[nodiscard]] static constexpr Vector4 UnitY() noexcept { return { 0.0f, 1.0f, 0.0f, 0.0f }; }
		// Returns the Vector4 (0, 0, 1, 0).
		[[nodiscard]] static constexpr Vector4 UnitZ() noexcept { return { 0.0f, 0.0f, 1.0f, 0.0f }; }
		// Returns the Vector4 (0, 0, 0, 1).
		[[nodiscard]] static constexpr Vector4 UnitW() noexcept { return { 0.0f, 0.0f, 0.0f, 1.0f }; }

		// Calculates the length of the vector.
		[[nodiscard]] constexpr float Length() const noexcept {
			return MathHelper::Sqrt(LengthSquared());
		}

		// Calculates the length of the vector squared.
		[[nodiscard]] constexpr float LengthSquared() const noexcept {
			return (X * X + Y * Y + Z * Z + W * W);
		}

		// Calculates the distance between two vectors.
		[[nodiscard]] static constexpr float Distance(Vector4 value1, Vector4 value2) noexcept {
			return MathHelper::Sqrt(DistanceSquared(value1, value2));
		}

		// Calculates the distance between two vectors squared.
		[[nodiscard]] static constexpr float DistanceSquared(Vector4 value1, Vector4 value2) noexcept {
			const auto num1 = value1.X - value2.X;
			const auto num2 = value1.Y - value2.Y;
			const auto num3 = value1.Z - value2.Z;
			const auto num4 = value1.W - value2.W;
			return num1 * num1 + num2 * num2 + num3 * num3 + num4 * num4;
		}

		// Calculates the dot product of two vectors.
		[[nodiscard]] static constexpr float Dot(Vector4 vector1, Vector4 vector2) noexcept {
			return vector1.X * vector2.X + vector1.Y * vector2.Y + vector1.Z * vector2.Z + vector1.W * vector2.W;
		}

		// Creates a unit vector from the specified vector.
		constexpr void Normalize() noexcept {
			const auto len = Length();
			if (len > 0.0f) {
				const auto inv = 1.0f / len;
				X *= inv;
				Y *= inv;
				Z *= inv;
				W *= inv;
			}
		}

		// Creates a unit vector from the specified vector.
		[[nodiscard]] constexpr static Vector4 Normalize(Vector4 vector) noexcept {
			vector.Normalize();
			return vector;
		}

		// Returns a vector that contains the lowest value from each matching pair of components.
		[[nodiscard]] static constexpr Vector4 Min(Vector4 value1, Vector4 value2) noexcept {
			return {
				value1.X < value2.X ? value1.X : value2.X,
				value1.Y < value2.Y ? value1.Y : value2.Y,
				value1.Z < value2.Z ? value1.Z : value2.Z,
				value1.W < value2.W ? value1.W : value2.W
			};
		}

		// Returns a vector that contains the highest value from each matching pair of components.
		[[nodiscard]] static constexpr Vector4 Max(Vector4 value1, Vector4 value2) noexcept {
			return {
				value1.X > value2.X ? value1.X : value2.X,
				value1.Y > value2.Y ? value1.Y : value2.Y,
				value1.Z > value2.Z ? value1.Z : value2.Z,
				value1.W > value2.W ? value1.W : value2.W
			};
		}

		// Restricts a value to be within a specified range.
		[[nodiscard]] static constexpr Vector4 Clamp(Vector4 value1, Vector4 min, Vector4 max) noexcept {
			const auto num1 = value1.X > max.X ? max.X : value1.X;
			const auto num2 = num1 < min.X ? min.X : num1;
			const auto num3 = value1.Y > max.Y ? max.Y : value1.Y;
			const auto num4 = num3 < min.Y ? min.Y : num3;
			const auto num5 = value1.Z > max.Z ? max.Z : value1.Z;
			const auto num6 = num5 < min.Z ? min.Z : num5;
			const auto num7 = value1.W > max.W ? max.W : value1.W;
			const auto num8 = num7 < min.W ? min.W : num7;
			return { num2, num4, num6, num8 };
		}

		// Performs a linear interpolation between two vectors.
		[[nodiscard]] static constexpr Vector4 Lerp(Vector4 value1, Vector4 value2, float amount) noexcept {
			return {
				value1.X + (value2.X - value1.X) * amount,
				value1.Y + (value2.Y - value1.Y) * amount,
				value1.Z + (value2.Z - value1.Z) * amount,
				value1.W + (value2.W - value1.W) * amount
			};
		}

		// Returns a Vector4 containing the 4D Cartesian coordinates of a point specified in barycentric coordinates.
		[[nodiscard]] static constexpr Vector4 Barycentric(Vector4 value1, Vector4 value2, Vector4 value3, float amount1, float amount2) noexcept {
			return {
				value1.X + amount1 * (value2.X - value1.X) + amount2 * (value3.X - value1.X),
				value1.Y + amount1 * (value2.Y - value1.Y) + amount2 * (value3.Y - value1.Y),
				value1.Z + amount1 * (value2.Z - value1.Z) + amount2 * (value3.Z - value1.Z),
				value1.W + amount1 * (value2.W - value1.W) + amount2 * (value3.W - value1.W)
			};
		}

		// Interpolates between two values using a cubic equation.
		[[nodiscard]] static constexpr Vector4 SmoothStep(Vector4 value1, Vector4 value2, float amount) noexcept {
			amount = amount > 1.0f ? 1.0f : (amount < 0.0f ? 0.0f : amount);
			amount = amount * amount * (3.0f - 2.0f * amount);
			return {
				value1.X + (value2.X - value1.X) * amount,
				value1.Y + (value2.Y - value1.Y) * amount,
				value1.Z + (value2.Z - value1.Z) * amount,
				value1.W + (value2.W - value1.W) * amount
			};
		}

		// Performs a Catmull-Rom interpolation using the specified positions.
		[[nodiscard]] static constexpr Vector4 CatmullRom(Vector4 value1, Vector4 value2, Vector4 value3, Vector4 value4, float amount) noexcept {
			const auto num1 = amount * amount;
			const auto num2 = amount * num1;
			return {
				0.5f * (2.0f * value2.X + (-value1.X + value3.X) * amount + (2.0f * value1.X - 5.0f * value2.X + 4.0f * value3.X - value4.X) * num1 + (-value1.X + 3.0f * value2.X - 3.0f * value3.X + value4.X) * num2),
				0.5f * (2.0f * value2.Y + (-value1.Y + value3.Y) * amount + (2.0f * value1.Y - 5.0f * value2.Y + 4.0f * value3.Y - value4.Y) * num1 + (-value1.Y + 3.0f * value2.Y - 3.0f * value3.Y + value4.Y) * num2),
				0.5f * (2.0f * value2.Z + (-value1.Z + value3.Z) * amount + (2.0f * value1.Z - 5.0f * value2.Z + 4.0f * value3.Z - value4.Z) * num1 + (-value1.Z + 3.0f * value2.Z - 3.0f * value3.Z + value4.Z) * num2),
				0.5f * (2.0f * value2.W + (-value1.W + value3.W) * amount + (2.0f * value1.W - 5.0f * value2.W + 4.0f * value3.W - value4.W) * num1 + (-value1.W + 3.0f * value2.W - 3.0f * value3.W + value4.W) * num2)
			};
		}

		// Performs a Hermite spline interpolation.
		[[nodiscard]] static constexpr Vector4 Hermite(Vector4 value1, Vector4 tangent1, Vector4 value2, Vector4 tangent2, float amount) noexcept {
			const auto num1 = amount * amount;
			const auto num2 = amount * num1;
			const auto num3 = (2.0f * num2 - 3.0f * num1 + 1.0f);
			const auto num4 = (-2.0f * num2 + 3.0f * num1);
			const auto num5 = num2 - 2.0f * num1 + amount;
			const auto num6 = num2 - num1;
			return {
				(value1.X * num3 + value2.X * num4 + tangent1.X * num5 + tangent2.X * num6),
				(value1.Y * num3 + value2.Y * num4 + tangent1.Y * num5 + tangent2.Y * num6),
				(value1.Z * num3 + value2.Z * num4 + tangent1.Z * num5 + tangent2.Z * num6),
				(value1.W * num3 + value2.W * num4 + tangent1.W * num5 + tangent2.W * num6)
			};
		}

		// Transforms a Vector2 by the given Matrix.
		[[nodiscard]] static constexpr Vector4 Transform(Vector2 position, Matrix const& matrix) noexcept;
		// Transforms a Vector3 by the given Matrix.
		[[nodiscard]] static constexpr Vector4 Transform(Vector3 position, Matrix const& matrix) noexcept;
		// Transforms a Vector4 by the specified Matrix.
		[[nodiscard]] static constexpr Vector4 Transform(Vector4 vector, Matrix const& matrix) noexcept;
		// Transforms a Vector2 by a specified Quaternion into a Vector4.
		[[nodiscard]] static constexpr Vector4 Transform(Vector2 value, Quaternion rotation) noexcept;
		// Transforms a Vector3 by a specified Quaternion into a Vector4.
		[[nodiscard]] static constexpr Vector4 Transform(Vector3 value, Quaternion rotation) noexcept;

		static constexpr void Transform(
			std::span<const Vector4> sourceArray,
			const Matrix& matrix,
			std::span<Vector4> destinationArray) noexcept;

		static constexpr void Transform(
			std::span<const Vector4> sourceArray,
			std::size_t sourceIndex,
			const Matrix& matrix,
			std::span<Vector4> destinationArray,
			std::size_t destinationIndex,
			std::size_t length) noexcept;

		static constexpr void Transform(
			std::span<const Vector4> sourceArray,
			const Quaternion& rotation,
			std::span<Vector4> destinationArray) noexcept;

		static constexpr void Transform(
			std::span<const Vector4> sourceArray,
			std::size_t sourceIndex,
			const Quaternion& rotation,
			std::span<Vector4> destinationArray,
			std::size_t destinationIndex,
			std::size_t length) noexcept;

		// Returns a vector pointing in the opposite direction.
		[[nodiscard]] static constexpr Vector4 Negate(Vector4 value) noexcept {
			return { -value.X, -value.Y, -value.Z, -value.W };
		}

		// Adds two vectors.
		[[nodiscard]] static constexpr Vector4 Add(Vector4 value1, Vector4 value2) noexcept {
			return { value1.X + value2.X, value1.Y + value2.Y, value1.Z + value2.Z, value1.W + value2.W };
		}

		// Subtracts a vector from a vector.
		[[nodiscard]] static constexpr Vector4 Subtract(Vector4 value1, Vector4 value2) noexcept {
			return { value1.X - value2.X, value1.Y - value2.Y, value1.Z - value2.Z, value1.W - value2.W };
		}

		// Multiplies a vector by another vector.
		[[nodiscard]] static constexpr Vector4 Multiply(Vector4 value1, Vector4 value2) noexcept {
			return { value1.X * value2.X, value1.Y * value2.Y, value1.Z * value2.Z, value1.W * value2.W };
		}

		// Multiplies a vector by a scalar.
		[[nodiscard]] static constexpr Vector4 Multiply(Vector4 value1, float scaleFactor) noexcept {
			return { value1.X * scaleFactor, value1.Y * scaleFactor, value1.Z * scaleFactor, value1.W * scaleFactor };
		}

		// Divides a vector by another vector.
		[[nodiscard]] static constexpr Vector4 Divide(Vector4 value1, Vector4 value2) noexcept {
			return { value1.X / value2.X, value1.Y / value2.Y, value1.Z / value2.Z, value1.W / value2.W };
		}

		// Divides a vector by a scalar.
		[[nodiscard]] static constexpr Vector4 Divide(Vector4 value1, float divider) noexcept {
			const auto inv = 1.0f / divider;
			return { value1.X * inv, value1.Y * inv, value1.Z * inv, value1.W * inv };
		}

		[[nodiscard]] constexpr Vector4 operator-() const noexcept {
			return Vector4::Negate(*this);
		}

		constexpr Vector4& operator+=(Vector4 other) noexcept {
			X += other.X;
			Y += other.Y;
			Z += other.Z;
			W += other.W;
			return *this;
		}

		constexpr Vector4& operator-=(Vector4 other) noexcept {
			X -= other.X;
			Y -= other.Y;
			Z -= other.Z;
			W -= other.W;
			return *this;
		}

		constexpr Vector4& operator*=(Vector4 other) noexcept {
			X *= other.X;
			Y *= other.Y;
			Z *= other.Z;
			W *= other.W;
			return *this;
		}

		constexpr Vector4& operator*=(float factor) noexcept {
			X *= factor;
			Y *= factor;
			Z *= factor;
			W *= factor;
			return *this;
		}

		constexpr Vector4& operator/=(Vector4 other) noexcept {
			X /= other.X;
			Y /= other.Y;
			Z /= other.Z;
			W /= other.W;
			return *this;
		}

		constexpr Vector4& operator/=(float divider) noexcept {
			const auto inv = 1.0f / divider;
			X *= inv;
			Y *= inv;
			Z *= inv;
			W *= inv;
			return *this;
		}

		[[nodiscard]] friend constexpr Vector4 operator+(Vector4 value1, Vector4 value2) noexcept {
			return Vector4::Add(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector4 operator-(Vector4 value1, Vector4 value2) noexcept {
			return Vector4::Subtract(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector4 operator*(Vector4 value1, Vector4 value2) noexcept {
			return Vector4::Multiply(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector4 operator*(Vector4 value, float factor) noexcept {
			return Vector4::Multiply(value, factor);
		}

		[[nodiscard]] friend constexpr Vector4 operator*(float factor, Vector4 value) noexcept {
			return Vector4::Multiply(value, factor);
		}

		[[nodiscard]] friend constexpr Vector4 operator/(Vector4 value1, Vector4 value2) noexcept {
			return Vector4::Divide(value1, value2);
		}

		[[nodiscard]] friend constexpr Vector4 operator/(Vector4 value, float divider) noexcept {
			return Vector4::Divide(value, divider);
		}

		[[nodiscard]] friend constexpr Vector4 operator/(float scalar, Vector4 value) noexcept {
			return { scalar / value.X, scalar / value.Y, scalar / value.Z, scalar / value.W };
		}

		[[nodiscard]] constexpr bool operator==(const Vector4& other) const noexcept = default;
	};

	//////////////////////////////////////////////////////////////////
	// MATRIX														//
	//////////////////////////////////////////////////////////////////

	// Defines a matrix.
	struct Matrix final {
		// Value at row 1 column 1 of the matrix.
		float M11{ 0 };
		// Value at row 1 column 2 of the matrix.
		float M12{ 0 };
		// Value at row 1 column 3 of the matrix.
		float M13{ 0 };
		// Value at row 1 column 4 of the matrix.
		float M14{ 0 };
		// Value at row 2 column 1 of the matrix.
		float M21{ 0 };
		// Value at row 2 column 2 of the matrix.
		float M22{ 0 };
		// Value at row 2 column 3 of the matrix.
		float M23{ 0 };
		// Value at row 2 column 4 of the matrix.
		float M24{ 0 };
		// Value at row 3 column 1 of the matrix.
		float M31{ 0 };
		// Value at row 3 column 2 of the matrix.
		float M32{ 0 };
		// Value at row 3 column 3 of the matrix.
		float M33{ 0 };
		// Value at row 3 column 4 of the matrix.
		float M34{ 0 };
		// Value at row 4 column 1 of the matrix.
		float M41{ 0 };
		// Value at row 4 column 2 of the matrix.
		float M42{ 0 };
		// Value at row 4 column 3 of the matrix.
		float M43{ 0 };
		// Value at row 4 column 4 of the matrix.
		float M44{ 0 };

		// Initializes a new instance of Matrix.
		constexpr Matrix() noexcept = default;

		// Initializes a new instance of Matrix.
		constexpr Matrix(
			float M11, float M12, float M13, float M14,
			float M21, float M22, float M23, float M24,
			float M31, float M32, float M33, float M34,
			float M41, float M42, float M43, float M44) noexcept :
			M11(M11), M12(M12), M13(M13), M14(M14),
			M21(M21), M22(M22), M23(M23), M24(M24),
			M31(M31), M32(M32), M33(M33), M34(M34),
			M41(M41), M42(M42), M43(M43), M44(M44) {}

		// Returns an instance of the identity matrix.
		[[nodiscard]] constexpr static const Matrix& Identity() noexcept;

		// Gets the up vector of the Matrix.
		[[nodiscard]] constexpr Vector3 Up() const noexcept { return Vector3(M21, M22, M23); }
		// Gets the down vector of the Matrix.
		[[nodiscard]] constexpr Vector3 Down() const noexcept { return Vector3(-M21, -M22, -M23); }
		// Gets the right vector of the Matrix.
		[[nodiscard]] constexpr Vector3 Right() const noexcept { return Vector3(M11, M12, M13); }
		// Gets the left vector of the Matrix.
		[[nodiscard]] constexpr Vector3 Left() const noexcept { return Vector3(-M11, -M12, -M13); }
		// Gets the forward vector of the Matrix.
		[[nodiscard]] constexpr Vector3 Forward() const noexcept { return Vector3(-M31, -M32, -M33); }
		// Gets the backward vector of the Matrix.
		[[nodiscard]] constexpr Vector3 Backward() const noexcept { return Vector3(M31, M32, M33); }
		// Gets the translation vector of the Matrix.
		[[nodiscard]] constexpr Vector3 Translation() const noexcept { return Vector3(M41, M42, M43); }

		// Sets the up vector of the Matrix.
		constexpr void Up(Vector3 value) noexcept {
			M21 = value.X;
			M22 = value.Y;
			M23 = value.Z;
		}

		// Sets the down vector of the Matrix.
		constexpr void Down(Vector3 value) noexcept {
			M21 = -value.X;
			M22 = -value.Y;
			M23 = -value.Z;
		}

		// Sets the right vector of the Matrix.
		constexpr void Right(Vector3 value) noexcept {
			M11 = value.X;
			M12 = value.Y;
			M13 = value.Z;
		}

		// Sets the left vector of the Matrix.
		constexpr void Left(Vector3 value) noexcept {
			M11 = -value.X;
			M12 = -value.Y;
			M13 = -value.Z;
		}

		// Sets the forward vector of the Matrix.
		constexpr void Forward(Vector3 value) noexcept {
			M31 = -value.X;
			M32 = -value.Y;
			M33 = -value.Z;
		}

		// Sets the backward vector of the Matrix.
		constexpr void Backward(Vector3 value) noexcept {
			M31 = value.X;
			M32 = value.Y;
			M33 = value.Z;
		}

		// Sets the translation vector of the Matrix.
		constexpr void Translation(Vector3 value) noexcept {
			M41 = value.X;
			M42 = value.Y;
			M43 = value.Z;
		}

		// Creates a spherical billboard that rotates around a specified object position.
		[[nodiscard]] static constexpr Matrix CreateBillboard(Vector3 objectPosition, Vector3 cameraPosition, Vector3 cameraUpVector, const Vector3* cameraForwardVector) noexcept {
			Vector3 result1;
			result1.X = objectPosition.X - cameraPosition.X;
			result1.Y = objectPosition.Y - cameraPosition.Y;
			result1.Z = objectPosition.Z - cameraPosition.Z;
			const auto d = result1.LengthSquared();

			if (d < 0.0001f)
				result1 = cameraForwardVector ? -*cameraForwardVector : Vector3::Forward();
			else
				result1 = Vector3::Multiply(result1, 1.0f / MathHelper::Sqrt(d));

			auto result2 = Vector3::Cross(cameraUpVector, result1);
			result2.Normalize();

			const auto result3 = Vector3::Cross(result1, result2);
			Matrix billboard;
			billboard.M11 = result2.X;
			billboard.M12 = result2.Y;
			billboard.M13 = result2.Z;
			billboard.M14 = 0.0f;
			billboard.M21 = result3.X;
			billboard.M22 = result3.Y;
			billboard.M23 = result3.Z;
			billboard.M24 = 0.0f;
			billboard.M31 = result1.X;
			billboard.M32 = result1.Y;
			billboard.M33 = result1.Z;
			billboard.M34 = 0.0f;
			billboard.M41 = objectPosition.X;
			billboard.M42 = objectPosition.Y;
			billboard.M43 = objectPosition.Z;
			billboard.M44 = 1.0f;
			return billboard;
		}

		// Creates a cylindrical billboard that rotates around a specified axis.
		[[nodiscard]] static constexpr Matrix CreateConstrainedBillboard(
			Vector3 objectPosition,
			Vector3 cameraPosition,
			Vector3 rotateAxis,
			const Vector3* cameraForwardVector,
			const Vector3* objectForwardVector) noexcept {
			Vector3 result1;
			result1.X = objectPosition.X - cameraPosition.X;
			result1.Y = objectPosition.Y - cameraPosition.Y;
			result1.Z = objectPosition.Z - cameraPosition.Z;
			const auto d = result1.LengthSquared();
			if (d < 0.0001f)
				result1 = cameraForwardVector ? -*cameraForwardVector : Vector3::Forward();
			else
				result1 = Vector3::Multiply(result1, 1.0f / MathHelper::Sqrt(d));

			const auto vector2 = rotateAxis;
			float result2 = Vector3::Dot(rotateAxis, result1);
			Vector3 result3;
			Vector3 result4;
			if (MathHelper::Abs(result2) > 0.99825465f) {
				if (objectForwardVector) {
					result3 = *objectForwardVector;
					result2 = Vector3::Dot(rotateAxis, result3);

					if (MathHelper::Abs(result2) > 0.99825465f)
						result3 = MathHelper::Abs(Vector3::Dot(rotateAxis, Vector3::Forward())) > 0.99825465f ? Vector3::Right() : Vector3::Forward();
				}
				else
					result3 = MathHelper::Abs(Vector3::Dot(rotateAxis, Vector3::Forward())) > 0.99825465f ? Vector3::Right() : Vector3::Forward();

				result4 = Vector3::Cross(rotateAxis, result3);
				result4.Normalize();
				result3 = Vector3::Cross(result4, rotateAxis);
				result3.Normalize();
			}
			else {
				result4 = Vector3::Cross(rotateAxis, result1);
				result4.Normalize();
				result3 = Vector3::Cross(result4, vector2);
				result3.Normalize();
			}
			Matrix constrainedBillboard;
			constrainedBillboard.M11 = result4.X;
			constrainedBillboard.M12 = result4.Y;
			constrainedBillboard.M13 = result4.Z;
			constrainedBillboard.M14 = 0.0f;
			constrainedBillboard.M21 = vector2.X;
			constrainedBillboard.M22 = vector2.Y;
			constrainedBillboard.M23 = vector2.Z;
			constrainedBillboard.M24 = 0.0f;
			constrainedBillboard.M31 = result3.X;
			constrainedBillboard.M32 = result3.Y;
			constrainedBillboard.M33 = result3.Z;
			constrainedBillboard.M34 = 0.0f;
			constrainedBillboard.M41 = objectPosition.X;
			constrainedBillboard.M42 = objectPosition.Y;
			constrainedBillboard.M43 = objectPosition.Z;
			constrainedBillboard.M44 = 1.0f;
			return constrainedBillboard;
		}

		// Creates a translation Matrix.
		[[nodiscard]] static constexpr Matrix CreateTranslation(Vector3 position) noexcept {
			return CreateTranslation(position.X, position.Y, position.Z);
		}

		// Creates a translation Matrix.
		[[nodiscard]] static constexpr Matrix CreateTranslation(float xPosition, float yPosition, float zPosition) noexcept {
			Matrix translation;
			translation.M11 = 1.0f;
			translation.M22 = 1.0f;
			translation.M33 = 1.0f;
			translation.M41 = xPosition;
			translation.M42 = yPosition;
			translation.M43 = zPosition;
			translation.M44 = 1.0f;
			return translation;
		}

		// Creates a scaling Matrix.
		[[nodiscard]] static constexpr Matrix CreateScale(float xScale, float yScale, float zScale) noexcept {
			Matrix scale;
			scale.M11 = xScale;
			scale.M22 = yScale;
			scale.M33 = zScale;
			scale.M44 = 1.0f;
			return scale;
		}

		// Creates a scaling Matrix.
		[[nodiscard]] static constexpr Matrix CreateScale(Vector3 scales) noexcept {
			return CreateScale(scales.X, scales.Y, scales.Z);
		}

		// Creates a scaling Matrix.
		[[nodiscard]] static constexpr Matrix CreateScale(float scale) noexcept {
			return CreateScale(scale, scale, scale);
		}

		// Returns an x-axis rotation matrix.
		[[nodiscard]] static constexpr Matrix CreateRotationX(float radians) noexcept {
			const auto num1 = MathHelper::Cos(radians);
			const auto num2 = MathHelper::Sin(radians);
			Matrix rotationX;
			rotationX.M11 = 1.0f;
			rotationX.M22 = num1;
			rotationX.M23 = num2;
			rotationX.M32 = -num2;
			rotationX.M33 = num1;
			rotationX.M44 = 1.0f;
			return rotationX;
		}

		// Returns a y-axis rotation matrix.
		[[nodiscard]] static constexpr Matrix CreateRotationY(float radians) noexcept {
			const auto num1 = MathHelper::Cos(radians);
			const auto num2 = MathHelper::Sin(radians);
			Matrix rotationY;
			rotationY.M11 = num1;
			rotationY.M13 = -num2;
			rotationY.M22 = 1.0f;
			rotationY.M31 = num2;
			rotationY.M33 = num1;
			rotationY.M44 = 1.0f;
			return rotationY;
		}

		// Returns a z-axis rotation matrix.
		[[nodiscard]] static constexpr Matrix CreateRotationZ(float radians) noexcept {
			const auto num1 = MathHelper::Cos(radians);
			const auto num2 = MathHelper::Sin(radians);
			Matrix rotationZ;
			rotationZ.M11 = num1;
			rotationZ.M12 = num2;
			rotationZ.M21 = -num2;
			rotationZ.M22 = num1;
			rotationZ.M33 = 1.0f;
			rotationZ.M44 = 1.0f;
			return rotationZ;
		}

		// Creates a new Matrix that rotates around an arbitrary vector.
		[[nodiscard]] static constexpr Matrix CreateFromAxisAngle(Vector3 axis, float angle) noexcept {
			const auto x = axis.X;
			const auto y = axis.Y;
			const auto z = axis.Z;
			const auto num1 = MathHelper::Sin(angle);
			const auto num2 = MathHelper::Cos(angle);
			const auto num3 = x * x;
			const auto num4 = y * y;
			const auto num5 = z * z;
			const auto num6 = x * y;
			const auto num7 = x * z;
			const auto num8 = y * z;
			Matrix fromAxisAngle;
			fromAxisAngle.M11 = num3 + num2 * (1.0f - num3);
			fromAxisAngle.M12 = (num6 - num2 * num6 + num1 * z);
			fromAxisAngle.M13 = (num7 - num2 * num7 - num1 * y);
			fromAxisAngle.M21 = (num6 - num2 * num6 - num1 * z);
			fromAxisAngle.M22 = num4 + num2 * (1.0f - num4);
			fromAxisAngle.M23 = (num8 - num2 * num8 + num1 * x);
			fromAxisAngle.M31 = (num7 - num2 * num7 + num1 * y);
			fromAxisAngle.M32 = (num8 - num2 * num8 - num1 * x);
			fromAxisAngle.M33 = num5 + num2 * (1.0f - num5);
			fromAxisAngle.M44 = 1.0f;
			return fromAxisAngle;
		}

		// Builds a perspective projection matrix based on a field of view.
		[[nodiscard]] static constexpr Matrix CreatePerspectiveFieldOfView(float fieldOfView, float aspectRatio, float nearPlaneDistance, float farPlaneDistance) noexcept {
			assert((fieldOfView > 0.0f && fieldOfView < 3.14159274f) && "fieldOfView out of range.");
			assert(nearPlaneDistance > 0.0f && "nearPlaneDistance <= 0");
			assert(farPlaneDistance > 0.0f && "farPlaneDistance <= 0");
			assert((nearPlaneDistance < farPlaneDistance) && "nearPlaneDistance >= farPlaneDistance");

			const auto num1 = 1.0f / MathHelper::Tan(fieldOfView * 0.5f);
			const auto num2 = num1 / aspectRatio;
			Matrix perspectiveFieldOfView;
			perspectiveFieldOfView.M11 = num2;
			perspectiveFieldOfView.M22 = num1;
			perspectiveFieldOfView.M33 = farPlaneDistance / (nearPlaneDistance - farPlaneDistance);
			perspectiveFieldOfView.M34 = -1.0f;
			perspectiveFieldOfView.M43 = nearPlaneDistance * farPlaneDistance / (nearPlaneDistance - farPlaneDistance);
			return perspectiveFieldOfView;
		}

		// Builds a perspective projection matrix.
		[[nodiscard]] static constexpr Matrix CreatePerspective(float width, float height, float nearPlaneDistance, float farPlaneDistance) noexcept {
			assert(nearPlaneDistance > 0.0f && "nearPlaneDistance <= 0");
			assert(farPlaneDistance > 0.0f && "farPlaneDistance <= 0");
			assert((nearPlaneDistance < farPlaneDistance) && "nearPlaneDistance >= farPlaneDistance");

			Matrix perspective;
			perspective.M11 = 2.0f * nearPlaneDistance / width;
			perspective.M22 = 2.0f * nearPlaneDistance / height;
			perspective.M33 = farPlaneDistance / (nearPlaneDistance - farPlaneDistance);
			perspective.M34 = -1.0f;
			perspective.M43 = (nearPlaneDistance * farPlaneDistance / (nearPlaneDistance - farPlaneDistance));
			return perspective;
		}

		// Builds a customized perspective projection matrix.
		[[nodiscard]] static constexpr Matrix CreatePerspectiveOffCenter(float left, float right, float bottom, float top, float nearPlaneDistance, float farPlaneDistance) noexcept {
			assert(nearPlaneDistance > 0.0f && "nearPlaneDistance <= 0");
			assert(farPlaneDistance > 0.0f && "farPlaneDistance <= 0");
			assert((nearPlaneDistance < farPlaneDistance) && "nearPlaneDistance >= farPlaneDistance");

			Matrix perspectiveOffCenter;
			perspectiveOffCenter.M11 = (2.0f * nearPlaneDistance / (right - left));
			perspectiveOffCenter.M22 = (2.0f * nearPlaneDistance / (top - bottom));
			perspectiveOffCenter.M31 = (left + right) / (right - left);
			perspectiveOffCenter.M32 = (top + bottom) / (top - bottom);
			perspectiveOffCenter.M33 = farPlaneDistance / (nearPlaneDistance - farPlaneDistance);
			perspectiveOffCenter.M34 = -1.0f;
			perspectiveOffCenter.M43 = (nearPlaneDistance * farPlaneDistance / (nearPlaneDistance - farPlaneDistance));
			return perspectiveOffCenter;
		}

		// Builds an orthogonal projection matrix.
		[[nodiscard]] static constexpr Matrix CreateOrthographic(float width, float height, float zNearPlane, float zFarPlane) noexcept {
			Matrix orthographic;
			orthographic.M11 = 2.0f / width;
			orthographic.M22 = 2.0f / height;
			orthographic.M33 = (1.0f / (zNearPlane - zFarPlane));
			orthographic.M43 = zNearPlane / (zNearPlane - zFarPlane);
			orthographic.M44 = 1.0f;
			return orthographic;
		}

		// Builds a customized orthogonal projection matrix.
		[[nodiscard]] static constexpr Matrix CreateOrthographicOffCenter(
			float left, float right, float bottom, float top, float zNearPlane, float zFarPlane) noexcept {
			Matrix orthographicOffCenter;
			orthographicOffCenter.M11 = (2.0f / (right - left));
			orthographicOffCenter.M22 = (2.0f / (top - bottom));
			orthographicOffCenter.M33 = (1.0f / (zNearPlane - zFarPlane));
			orthographicOffCenter.M41 = ((left + right) / (left - right));
			orthographicOffCenter.M42 = ((top + bottom) / (bottom - top));
			orthographicOffCenter.M43 = zNearPlane / (zNearPlane - zFarPlane);
			orthographicOffCenter.M44 = 1.0f;
			return orthographicOffCenter;
		}

		// Creates a view matrix.
		[[nodiscard]] static constexpr Matrix CreateLookAt(
			Vector3 cameraPosition, Vector3 cameraTarget, Vector3 cameraUpVector) noexcept {
			const auto vector3_1 = Vector3::Normalize(cameraPosition - cameraTarget);
			const auto vector3_2 = Vector3::Normalize(Vector3::Cross(cameraUpVector, vector3_1));
			const auto vector1 = Vector3::Cross(vector3_1, vector3_2);
			Matrix lookAt;
			lookAt.M11 = vector3_2.X;
			lookAt.M12 = vector1.X;
			lookAt.M13 = vector3_1.X;
			lookAt.M21 = vector3_2.Y;
			lookAt.M22 = vector1.Y;
			lookAt.M23 = vector3_1.Y;
			lookAt.M31 = vector3_2.Z;
			lookAt.M32 = vector1.Z;
			lookAt.M33 = vector3_1.Z;
			lookAt.M41 = -Vector3::Dot(vector3_2, cameraPosition);
			lookAt.M42 = -Vector3::Dot(vector1, cameraPosition);
			lookAt.M43 = -Vector3::Dot(vector3_1, cameraPosition);
			lookAt.M44 = 1.0f;
			return lookAt;
		}

		// Creates a world matrix.
		[[nodiscard]] static constexpr Matrix CreateWorld(
			Vector3 position, Vector3 forward, Vector3 up) noexcept {
			const auto vector3_1 = Vector3::Normalize(-forward);
			const auto vector2 = Vector3::Normalize(Vector3::Cross(up, vector3_1));
			const auto vector3_2 = Vector3::Cross(vector3_1, vector2);
			Matrix world;
			world.M11 = vector2.X;
			world.M12 = vector2.Y;
			world.M13 = vector2.Z;
			world.M21 = vector3_2.X;
			world.M22 = vector3_2.Y;
			world.M23 = vector3_2.Z;
			world.M31 = vector3_1.X;
			world.M32 = vector3_1.Y;
			world.M33 = vector3_1.Z;
			world.M41 = position.X;
			world.M42 = position.Y;
			world.M43 = position.Z;
			world.M44 = 1.0f;
			return world;
		}

		// Creates a rotation Matrix from a Quaternion.
		[[nodiscard]] static constexpr Matrix CreateFromQuaternion(Quaternion quaternion) noexcept;
		// Creates a new rotation matrix from a specified yaw, pitch, and roll.
		[[nodiscard]] static constexpr Matrix CreateFromYawPitchRoll(float yaw, float pitch, float roll) noexcept;


		// Transforms a Matrix by applying a Quaternion rotation.
		[[nodiscard]] static constexpr Matrix Transform(Matrix const& value, Quaternion rotation) noexcept;

		// Transposes the rows and columns of a matrix.
		[[nodiscard]] static constexpr Matrix Transpose(Matrix const& matrix) noexcept {
			Matrix matrix1;
			matrix1.M11 = matrix.M11;
			matrix1.M12 = matrix.M21;
			matrix1.M13 = matrix.M31;
			matrix1.M14 = matrix.M41;
			matrix1.M21 = matrix.M12;
			matrix1.M22 = matrix.M22;
			matrix1.M23 = matrix.M32;
			matrix1.M24 = matrix.M42;
			matrix1.M31 = matrix.M13;
			matrix1.M32 = matrix.M23;
			matrix1.M33 = matrix.M33;
			matrix1.M34 = matrix.M43;
			matrix1.M41 = matrix.M14;
			matrix1.M42 = matrix.M24;
			matrix1.M43 = matrix.M34;
			matrix1.M44 = matrix.M44;
			return matrix1;
		}

		//Extracts the scalar, translation, and rotation components from a 3D scale / rotate / translate(SRT)
		[[nodiscard]] constexpr bool Decompose(Vector3& scale, Quaternion& rotation, Vector3& translation) const noexcept;

		[[nodiscard]] constexpr float Determinant() const noexcept {
			const auto num1 = (M33 * M44 - M34 * M43);
			const auto num2 = (M32 * M44 - M34 * M42);
			const auto num3 = (M32 * M43 - M33 * M42);
			const auto num4 = (M31 * M44 - M34 * M41);
			const auto num5 = (M31 * M43 - M33 * M41);
			const auto num6 = (M31 * M42 - M32 * M41);
			return
				M11 * (M22 * num1 - M23 * num2 + M24 * num3) -
				M12 * (M21 * num1 - M23 * num4 + M24 * num5) +
				M13 * (M21 * num2 - M22 * num4 + M24 * num6) -
				M14 * (M21 * num3 - M22 * num5 + M23 * num6);
		}

		// Calculates the inverse of a matrix.
		[[nodiscard]] static constexpr Matrix Invert(Matrix const& matrix) noexcept {
			const auto m11 = matrix.M11;
			const auto m12 = matrix.M12;
			const auto m13 = matrix.M13;
			const auto m14 = matrix.M14;
			const auto m21 = matrix.M21;
			const auto m22 = matrix.M22;
			const auto m23 = matrix.M23;
			const auto m24 = matrix.M24;
			const auto m31 = matrix.M31;
			const auto m32 = matrix.M32;
			const auto m33 = matrix.M33;
			const auto m34 = matrix.M34;
			const auto m41 = matrix.M41;
			const auto m42 = matrix.M42;
			const auto m43 = matrix.M43;
			const auto m44 = matrix.M44;

			const auto num1 = (m33 * m44 - m34 * m43);
			const auto num2 = (m32 * m44 - m34 * m42);
			const auto num3 = (m32 * m43 - m33 * m42);
			const auto num4 = (m31 * m44 - m34 * m41);
			const auto num5 = (m31 * m43 - m33 * m41);
			const auto num6 = (m31 * m42 - m32 * m41);
			const auto num7 = (m22 * num1 - m23 * num2 + m24 * num3);
			const auto num8 = -(m21 * num1 - m23 * num4 + m24 * num5);
			const auto num9 = (m21 * num2 - m22 * num4 + m24 * num6);
			const auto num10 = -(m21 * num3 - m22 * num5 + m23 * num6);
			const auto num11 = (1.0f / (m11 * num7 + m12 * num8 + m13 * num9 + m14 * num10));

			Matrix matrix1;
			matrix1.M11 = num7 * num11;
			matrix1.M21 = num8 * num11;
			matrix1.M31 = num9 * num11;
			matrix1.M41 = num10 * num11;
			matrix1.M12 = -(m12 * num1 - m13 * num2 + m14 * num3) * num11;
			matrix1.M22 = (m11 * num1 - m13 * num4 + m14 * num5) * num11;
			matrix1.M32 = -(m11 * num2 - m12 * num4 + m14 * num6) * num11;
			matrix1.M42 = (m11 * num3 - m12 * num5 + m13 * num6) * num11;

			const auto num12 = (m23 * m44 - m24 * m43);
			const auto num13 = (m22 * m44 - m24 * m42);
			const auto num14 = (m22 * m43 - m23 * m42);
			const auto num15 = (m21 * m44 - m24 * m41);
			const auto num16 = (m21 * m43 - m23 * m41);
			const auto num17 = (m21 * m42 - m22 * m41);

			matrix1.M13 = (m12 * num12 - m13 * num13 + m14 * num14) * num11;
			matrix1.M23 = -(m11 * num12 - m13 * num15 + m14 * num16) * num11;
			matrix1.M33 = (m11 * num13 - m12 * num15 + m14 * num17) * num11;
			matrix1.M43 = -(m11 * num14 - m12 * num16 + m13 * num17) * num11;

			const auto num18 = (m23 * m34 - m24 * m33);
			const auto num19 = (m22 * m34 - m24 * m32);
			const auto num20 = (m22 * m33 - m23 * m32);
			const auto num21 = (m21 * m34 - m24 * m31);
			const auto num22 = (m21 * m33 - m23 * m31);
			const auto num23 = (m21 * m32 - m22 * m31);

			matrix1.M14 = -(m12 * num18 - m13 * num19 + m14 * num20) * num11;
			matrix1.M24 = (m11 * num18 - m13 * num21 + m14 * num22) * num11;
			matrix1.M34 = -(m11 * num19 - m12 * num21 + m14 * num23) * num11;
			matrix1.M44 = (m11 * num20 - m12 * num22 + m13 * num23) * num11;

			return matrix1;
		}

		// Linearly interpolates between the corresponding values of two matrices.
		[[nodiscard]] static constexpr Matrix Lerp(Matrix const& matrix1, Matrix const& matrix2, float amount) noexcept {
			Matrix matrix;
			matrix.M11 = matrix1.M11 + (matrix2.M11 - matrix1.M11) * amount;
			matrix.M12 = matrix1.M12 + (matrix2.M12 - matrix1.M12) * amount;
			matrix.M13 = matrix1.M13 + (matrix2.M13 - matrix1.M13) * amount;
			matrix.M14 = matrix1.M14 + (matrix2.M14 - matrix1.M14) * amount;
			matrix.M21 = matrix1.M21 + (matrix2.M21 - matrix1.M21) * amount;
			matrix.M22 = matrix1.M22 + (matrix2.M22 - matrix1.M22) * amount;
			matrix.M23 = matrix1.M23 + (matrix2.M23 - matrix1.M23) * amount;
			matrix.M24 = matrix1.M24 + (matrix2.M24 - matrix1.M24) * amount;
			matrix.M31 = matrix1.M31 + (matrix2.M31 - matrix1.M31) * amount;
			matrix.M32 = matrix1.M32 + (matrix2.M32 - matrix1.M32) * amount;
			matrix.M33 = matrix1.M33 + (matrix2.M33 - matrix1.M33) * amount;
			matrix.M34 = matrix1.M34 + (matrix2.M34 - matrix1.M34) * amount;
			matrix.M41 = matrix1.M41 + (matrix2.M41 - matrix1.M41) * amount;
			matrix.M42 = matrix1.M42 + (matrix2.M42 - matrix1.M42) * amount;
			matrix.M43 = matrix1.M43 + (matrix2.M43 - matrix1.M43) * amount;
			matrix.M44 = matrix1.M44 + (matrix2.M44 - matrix1.M44) * amount;
			return matrix;
		}

		// Negates individual elements of a matrix.
		[[nodiscard]] static constexpr Matrix Negate(Matrix const& matrix) noexcept {
			Matrix matrix1;
			matrix1.M11 = -matrix.M11;
			matrix1.M12 = -matrix.M12;
			matrix1.M13 = -matrix.M13;
			matrix1.M14 = -matrix.M14;
			matrix1.M21 = -matrix.M21;
			matrix1.M22 = -matrix.M22;
			matrix1.M23 = -matrix.M23;
			matrix1.M24 = -matrix.M24;
			matrix1.M31 = -matrix.M31;
			matrix1.M32 = -matrix.M32;
			matrix1.M33 = -matrix.M33;
			matrix1.M34 = -matrix.M34;
			matrix1.M41 = -matrix.M41;
			matrix1.M42 = -matrix.M42;
			matrix1.M43 = -matrix.M43;
			matrix1.M44 = -matrix.M44;
			return matrix1;
		}

		// Adds a matrix to another matrix.
		[[nodiscard]] static constexpr Matrix Add(Matrix const& matrix1, Matrix const& matrix2) noexcept {
			Matrix matrix;
			matrix.M11 = matrix1.M11 + matrix2.M11;
			matrix.M12 = matrix1.M12 + matrix2.M12;
			matrix.M13 = matrix1.M13 + matrix2.M13;
			matrix.M14 = matrix1.M14 + matrix2.M14;
			matrix.M21 = matrix1.M21 + matrix2.M21;
			matrix.M22 = matrix1.M22 + matrix2.M22;
			matrix.M23 = matrix1.M23 + matrix2.M23;
			matrix.M24 = matrix1.M24 + matrix2.M24;
			matrix.M31 = matrix1.M31 + matrix2.M31;
			matrix.M32 = matrix1.M32 + matrix2.M32;
			matrix.M33 = matrix1.M33 + matrix2.M33;
			matrix.M34 = matrix1.M34 + matrix2.M34;
			matrix.M41 = matrix1.M41 + matrix2.M41;
			matrix.M42 = matrix1.M42 + matrix2.M42;
			matrix.M43 = matrix1.M43 + matrix2.M43;
			matrix.M44 = matrix1.M44 + matrix2.M44;
			return matrix;
		}

		// Subtracts matrices.
		[[nodiscard]] static constexpr Matrix Subtract(Matrix const& matrix1, Matrix const& matrix2) noexcept {
			Matrix matrix;
			matrix.M11 = matrix1.M11 - matrix2.M11;
			matrix.M12 = matrix1.M12 - matrix2.M12;
			matrix.M13 = matrix1.M13 - matrix2.M13;
			matrix.M14 = matrix1.M14 - matrix2.M14;
			matrix.M21 = matrix1.M21 - matrix2.M21;
			matrix.M22 = matrix1.M22 - matrix2.M22;
			matrix.M23 = matrix1.M23 - matrix2.M23;
			matrix.M24 = matrix1.M24 - matrix2.M24;
			matrix.M31 = matrix1.M31 - matrix2.M31;
			matrix.M32 = matrix1.M32 - matrix2.M32;
			matrix.M33 = matrix1.M33 - matrix2.M33;
			matrix.M34 = matrix1.M34 - matrix2.M34;
			matrix.M41 = matrix1.M41 - matrix2.M41;
			matrix.M42 = matrix1.M42 - matrix2.M42;
			matrix.M43 = matrix1.M43 - matrix2.M43;
			matrix.M44 = matrix1.M44 - matrix2.M44;
			return matrix;
		}

		// Multiplies a matrix by another matrix.
		[[nodiscard]] static constexpr Matrix Multiply(Matrix const& matrix1, Matrix const& matrix2) noexcept {
			Matrix matrix;
			matrix.M11 = (matrix1.M11 * matrix2.M11 + matrix1.M12 * matrix2.M21 + matrix1.M13 * matrix2.M31 + matrix1.M14 * matrix2.M41);
			matrix.M12 = (matrix1.M11 * matrix2.M12 + matrix1.M12 * matrix2.M22 + matrix1.M13 * matrix2.M32 + matrix1.M14 * matrix2.M42);
			matrix.M13 = (matrix1.M11 * matrix2.M13 + matrix1.M12 * matrix2.M23 + matrix1.M13 * matrix2.M33 + matrix1.M14 * matrix2.M43);
			matrix.M14 = (matrix1.M11 * matrix2.M14 + matrix1.M12 * matrix2.M24 + matrix1.M13 * matrix2.M34 + matrix1.M14 * matrix2.M44);
			matrix.M21 = (matrix1.M21 * matrix2.M11 + matrix1.M22 * matrix2.M21 + matrix1.M23 * matrix2.M31 + matrix1.M24 * matrix2.M41);
			matrix.M22 = (matrix1.M21 * matrix2.M12 + matrix1.M22 * matrix2.M22 + matrix1.M23 * matrix2.M32 + matrix1.M24 * matrix2.M42);
			matrix.M23 = (matrix1.M21 * matrix2.M13 + matrix1.M22 * matrix2.M23 + matrix1.M23 * matrix2.M33 + matrix1.M24 * matrix2.M43);
			matrix.M24 = (matrix1.M21 * matrix2.M14 + matrix1.M22 * matrix2.M24 + matrix1.M23 * matrix2.M34 + matrix1.M24 * matrix2.M44);
			matrix.M31 = (matrix1.M31 * matrix2.M11 + matrix1.M32 * matrix2.M21 + matrix1.M33 * matrix2.M31 + matrix1.M34 * matrix2.M41);
			matrix.M32 = (matrix1.M31 * matrix2.M12 + matrix1.M32 * matrix2.M22 + matrix1.M33 * matrix2.M32 + matrix1.M34 * matrix2.M42);
			matrix.M33 = (matrix1.M31 * matrix2.M13 + matrix1.M32 * matrix2.M23 + matrix1.M33 * matrix2.M33 + matrix1.M34 * matrix2.M43);
			matrix.M34 = (matrix1.M31 * matrix2.M14 + matrix1.M32 * matrix2.M24 + matrix1.M33 * matrix2.M34 + matrix1.M34 * matrix2.M44);
			matrix.M41 = (matrix1.M41 * matrix2.M11 + matrix1.M42 * matrix2.M21 + matrix1.M43 * matrix2.M31 + matrix1.M44 * matrix2.M41);
			matrix.M42 = (matrix1.M41 * matrix2.M12 + matrix1.M42 * matrix2.M22 + matrix1.M43 * matrix2.M32 + matrix1.M44 * matrix2.M42);
			matrix.M43 = (matrix1.M41 * matrix2.M13 + matrix1.M42 * matrix2.M23 + matrix1.M43 * matrix2.M33 + matrix1.M44 * matrix2.M43);
			matrix.M44 = (matrix1.M41 * matrix2.M14 + matrix1.M42 * matrix2.M24 + matrix1.M43 * matrix2.M34 + matrix1.M44 * matrix2.M44);
			return matrix;
		}

		// Multiplies a matrix by a scalar value.
		[[nodiscard]] static constexpr Matrix Multiply(Matrix const& matrix1, float scaleFactor) noexcept {
			Matrix matrix;
			matrix.M11 = matrix1.M11 * scaleFactor;
			matrix.M12 = matrix1.M12 * scaleFactor;
			matrix.M13 = matrix1.M13 * scaleFactor;
			matrix.M14 = matrix1.M14 * scaleFactor;
			matrix.M21 = matrix1.M21 * scaleFactor;
			matrix.M22 = matrix1.M22 * scaleFactor;
			matrix.M23 = matrix1.M23 * scaleFactor;
			matrix.M24 = matrix1.M24 * scaleFactor;
			matrix.M31 = matrix1.M31 * scaleFactor;
			matrix.M32 = matrix1.M32 * scaleFactor;
			matrix.M33 = matrix1.M33 * scaleFactor;
			matrix.M34 = matrix1.M34 * scaleFactor;
			matrix.M41 = matrix1.M41 * scaleFactor;
			matrix.M42 = matrix1.M42 * scaleFactor;
			matrix.M43 = matrix1.M43 * scaleFactor;
			matrix.M44 = matrix1.M44 * scaleFactor;
			return matrix;
		}

		// Divides the components of a matrix by the components of another matrix.
		[[nodiscard]] static constexpr Matrix Divide(Matrix const& matrix1, Matrix const& matrix2) noexcept {
			Matrix matrix;
			matrix.M11 = matrix1.M11 / matrix2.M11;
			matrix.M12 = matrix1.M12 / matrix2.M12;
			matrix.M13 = matrix1.M13 / matrix2.M13;
			matrix.M14 = matrix1.M14 / matrix2.M14;
			matrix.M21 = matrix1.M21 / matrix2.M21;
			matrix.M22 = matrix1.M22 / matrix2.M22;
			matrix.M23 = matrix1.M23 / matrix2.M23;
			matrix.M24 = matrix1.M24 / matrix2.M24;
			matrix.M31 = matrix1.M31 / matrix2.M31;
			matrix.M32 = matrix1.M32 / matrix2.M32;
			matrix.M33 = matrix1.M33 / matrix2.M33;
			matrix.M34 = matrix1.M34 / matrix2.M34;
			matrix.M41 = matrix1.M41 / matrix2.M41;
			matrix.M42 = matrix1.M42 / matrix2.M42;
			matrix.M43 = matrix1.M43 / matrix2.M43;
			matrix.M44 = matrix1.M44 / matrix2.M44;
			return matrix;
		}

		// Divides a matrix by a scalar value.
		[[nodiscard]] static constexpr Matrix Divide(Matrix const& matrix1, float divider) noexcept {
			const auto inv = 1.0f / divider;
			Matrix matrix;
			matrix.M11 = matrix1.M11 * inv;
			matrix.M12 = matrix1.M12 * inv;
			matrix.M13 = matrix1.M13 * inv;
			matrix.M14 = matrix1.M14 * inv;
			matrix.M21 = matrix1.M21 * inv;
			matrix.M22 = matrix1.M22 * inv;
			matrix.M23 = matrix1.M23 * inv;
			matrix.M24 = matrix1.M24 * inv;
			matrix.M31 = matrix1.M31 * inv;
			matrix.M32 = matrix1.M32 * inv;
			matrix.M33 = matrix1.M33 * inv;
			matrix.M34 = matrix1.M34 * inv;
			matrix.M41 = matrix1.M41 * inv;
			matrix.M42 = matrix1.M42 * inv;
			matrix.M43 = matrix1.M43 * inv;
			matrix.M44 = matrix1.M44 * inv;
			return matrix;
		}

		[[nodiscard]] constexpr Matrix operator-() const noexcept {
			return Matrix::Negate(*this);
		}

		constexpr Matrix& operator+=(Matrix const& other) noexcept {
			*this = Add(*this, other);
			return *this;
		}

		constexpr Matrix& operator-=(Matrix const& other) noexcept {
			*this = Subtract(*this, other);
			return *this;
		}

		constexpr Matrix& operator*=(Matrix const& other) noexcept {
			*this = Multiply(*this, other);
			return *this;
		}

		constexpr Matrix& operator*=(float factor) noexcept {
			*this = Multiply(*this, factor);
			return *this;
		}

		constexpr Matrix& operator/=(Matrix const& other) noexcept {
			*this = Divide(*this, other);
			return *this;
		}

		constexpr Matrix& operator/=(float divider) noexcept {
			*this = Divide(*this, divider);
			return *this;
		}

		[[nodiscard]] friend constexpr Matrix operator+(Matrix const& matrix1, Matrix const& matrix2) noexcept {
			return Matrix::Add(matrix1, matrix2);
		}

		[[nodiscard]] friend constexpr Matrix operator-(Matrix const& matrix1, Matrix const& matrix2) noexcept {
			return Matrix::Subtract(matrix1, matrix2);
		}

		[[nodiscard]] friend constexpr Matrix operator*(Matrix const& matrix1, Matrix const& matrix2) noexcept {
			return Matrix::Multiply(matrix1, matrix2);
		}

		[[nodiscard]] friend constexpr Matrix operator*(Matrix const& matrix, float factor) noexcept {
			return Matrix::Multiply(matrix, factor);
		}

		[[nodiscard]] friend constexpr Matrix operator*(float factor, Matrix const& matrix) noexcept {
			return Matrix::Multiply(matrix, factor);
		}

		[[nodiscard]] friend constexpr Matrix operator/(Matrix const& matrix1, Matrix const& matrix2) noexcept {
			return Matrix::Divide(matrix1, matrix2);
		}

		[[nodiscard]] friend constexpr Matrix operator/(Matrix const& matrix, float divider) noexcept {
			return Matrix::Divide(matrix, divider);
		}

		[[nodiscard]] constexpr bool operator==(const Matrix& other) const noexcept = default;
	};

	//////////////////////////////////////////////////////////////////
	// QUATERNION													//
	//////////////////////////////////////////////////////////////////

	// Defines a four-dimensional vector (x,y,z,w), used to rotate an object about (x,y,z) by angle theta, where w = cos(theta/2).
	struct Quaternion final {
		// Specifies the x-value of the vector component of the quaternion.
		float X{ 0 };
		// Specifies the y-value of the vector component of the quaternion.
		float Y{ 0 };
		// Specifies the z-value of the vector component of the quaternion.
		float Z{ 0 };
		// Specifies the rotation component of the quaternion.
		float W{ 0 };

		// Initializes a new instance of Quaternion.
		constexpr Quaternion() noexcept = default;
		// Initializes a new instance of Quaternion.
		constexpr Quaternion(float X, float Y, float Z, float W) noexcept : X(X), Y(Y), Z(Z), W(W) {}
		// Initializes a new instance of Quaternion.
		constexpr Quaternion(Vector3 vectorPart, float scalarPart) noexcept : X(vectorPart.X), Y(vectorPart.Y), Z(vectorPart.Z), W(scalarPart) {}

		// Returns a Quaternion representing no rotation.
		[[nodiscard]] static constexpr Quaternion Identity() noexcept {
			return { 0.0f, 0.0f, 0.0f, 1.0f };
		}

		// Calculates the length squared of a Quaternion.
		[[nodiscard]] constexpr float LengthSquared() const noexcept {
			return X * X + Y * Y + Z * Z + W * W;
		}

		// Calculates the length of a Quaternion.
		[[nodiscard]] constexpr float Length() const noexcept { return MathHelper::Sqrt(LengthSquared()); }

		// Divides each component of a quaternion by the length of the quaternion.
		constexpr void Normalize() noexcept {
			const auto len = Length();
			if (len > 0.0f) {
				const auto inv = 1.0f / len;
				X *= inv;
				Y *= inv;
				Z *= inv;
				W *= inv;
			}
		}

		// Divides each component of a quaternion by the length of the quaternion.
		[[nodiscard]] static constexpr Quaternion Normalize(Quaternion quaternion) noexcept {
			quaternion.Normalize();
			return quaternion;
		}

		// Calculates the conjugate of a Quaternion.
		constexpr void Conjugate() noexcept {
			X = -X;
			Y = -Y;
			Z = -Z;
		}

		// Calculates the conjugate of a Quaternion.
		[[nodiscard]] static constexpr Quaternion Conjugate(Quaternion value) noexcept {
			return { -value.X, -value.Y, -value.Z, value.W };
		}

		// Returns the inverse of a Quaternion.
		[[nodiscard]] static constexpr Quaternion Inverse(Quaternion quaternion) noexcept {
			const auto lenSq = quaternion.LengthSquared();
			if (lenSq <= 0.0f)
				return {};

			const auto inv = 1.0f / lenSq;
			return {
				-quaternion.X * inv,
				-quaternion.Y * inv,
				-quaternion.Z * inv,
				quaternion.W * inv
			};
		}

		// Creates a Quaternion from a vector and an angle to rotate about the vector.
		[[nodiscard]] static constexpr Quaternion CreateFromAxisAngle(Vector3 axis, float angle) noexcept {
			const auto halfAngle = angle * 0.5f;
			const auto s = MathHelper::Sin(halfAngle);
			const auto c = MathHelper::Cos(halfAngle);
			return { axis.X * s, axis.Y * s, axis.Z * s, c };
		}

		// Creates a new Quaternion from specified yaw, pitch, and roll angles.
		[[nodiscard]] static constexpr Quaternion CreateFromYawPitchRoll(float yaw, float pitch, float roll) noexcept {
			const auto halfRoll = roll * 0.5f;
			const auto sinRoll = MathHelper::Sin(halfRoll);
			const auto cosRoll = MathHelper::Cos(halfRoll);
			const auto halfPitch = pitch * 0.5f;
			const auto sinPitch = MathHelper::Sin(halfPitch);
			const auto cosPitch = MathHelper::Cos(halfPitch);
			const auto halfYaw = yaw * 0.5f;
			const auto sinYaw = MathHelper::Sin(halfYaw);
			const auto cosYaw = MathHelper::Cos(halfYaw);

			return {
				(cosYaw * sinPitch * cosRoll + sinYaw * cosPitch * sinRoll),
				(sinYaw * cosPitch * cosRoll - cosYaw * sinPitch * sinRoll),
				(cosYaw * cosPitch * sinRoll - sinYaw * sinPitch * cosRoll),
				(cosYaw * cosPitch * cosRoll + sinYaw * sinPitch * sinRoll)
			};
		}

		// Creates a Quaternion from a rotation Matrix.
		[[nodiscard]] static constexpr Quaternion CreateFromRotationMatrix(Matrix const& matrix) noexcept {
			const auto trace = matrix.M11 + matrix.M22 + matrix.M33;

			Quaternion fromRotationMatrix;
			if (trace > 0.0f) {
				const auto s = MathHelper::Sqrt(trace + 1.0f);
				fromRotationMatrix.W = s * 0.5f;
				const auto inv = 0.5f / s;
				fromRotationMatrix.X = (matrix.M23 - matrix.M32) * inv;
				fromRotationMatrix.Y = (matrix.M31 - matrix.M13) * inv;
				fromRotationMatrix.Z = (matrix.M12 - matrix.M21) * inv;
			}
			else if (matrix.M11 >= matrix.M22 && matrix.M11 >= matrix.M33) {
				const auto s = MathHelper::Sqrt(1.0f + matrix.M11 - matrix.M22 - matrix.M33);
				const auto inv = 0.5f / s;
				fromRotationMatrix.X = 0.5f * s;
				fromRotationMatrix.Y = (matrix.M12 + matrix.M21) * inv;
				fromRotationMatrix.Z = (matrix.M13 + matrix.M31) * inv;
				fromRotationMatrix.W = (matrix.M23 - matrix.M32) * inv;
			}
			else if (matrix.M22 > matrix.M33) {
				const auto s = MathHelper::Sqrt(1.0f + matrix.M22 - matrix.M11 - matrix.M33);
				const auto inv = 0.5f / s;
				fromRotationMatrix.X = (matrix.M21 + matrix.M12) * inv;
				fromRotationMatrix.Y = 0.5f * s;
				fromRotationMatrix.Z = (matrix.M32 + matrix.M23) * inv;
				fromRotationMatrix.W = (matrix.M31 - matrix.M13) * inv;
			}
			else {
				const auto s = MathHelper::Sqrt(1.0f + matrix.M33 - matrix.M11 - matrix.M22);
				const auto inv = 0.5f / s;
				fromRotationMatrix.X = (matrix.M31 + matrix.M13) * inv;
				fromRotationMatrix.Y = (matrix.M32 + matrix.M23) * inv;
				fromRotationMatrix.Z = 0.5f * s;
				fromRotationMatrix.W = (matrix.M12 - matrix.M21) * inv;
			}
			return fromRotationMatrix;
		}

		// Calculates the dot product of two Quaternions.
		[[nodiscard]] static constexpr float Dot(Quaternion quaternion1, Quaternion quaternion2) noexcept {
			return quaternion1.X * quaternion2.X + quaternion1.Y * quaternion2.Y + quaternion1.Z * quaternion2.Z + quaternion1.W * quaternion2.W;
		}

		// Interpolates between two quaternions, using spherical linear interpolation.
		[[nodiscard]] static constexpr Quaternion Slerp(Quaternion quaternion1, Quaternion quaternion2, float amount) noexcept {
			auto cosOmega = Dot(quaternion1, quaternion2);
			bool flip = false;

			if (cosOmega < 0.0f) {
				flip = true;
				cosOmega = -cosOmega;
			}

			float s1 = 0.0f;
			float s2 = 0.0f;

			if (cosOmega > 0.999999f) {
				s1 = 1.0f - amount;
				s2 = flip ? -amount : amount;
			}
			else {
				const auto clampedCos = MathHelper::Clamp(cosOmega, -1.0f, 1.0f);
				const auto omega = MathHelper::Acos(clampedCos);
				const auto invSinOmega = 1.0f / MathHelper::Sin(omega);
				s1 = MathHelper::Sin((1.0f - amount) * omega) * invSinOmega;
				s2 = flip ? -MathHelper::Sin(amount * omega) * invSinOmega : MathHelper::Sin(amount * omega) * invSinOmega;
			}

			return {
				s1 * quaternion1.X + s2 * quaternion2.X,
				s1 * quaternion1.Y + s2 * quaternion2.Y,
				s1 * quaternion1.Z + s2 * quaternion2.Z,
				s1 * quaternion1.W + s2 * quaternion2.W
			};
		}

		// Linearly interpolates between two quaternions.
		[[nodiscard]] static constexpr Quaternion Lerp(Quaternion quaternion1, Quaternion quaternion2, float amount) noexcept {
			const auto invAmount = 1.0f - amount;
			Quaternion quaternion;

			if (Dot(quaternion1, quaternion2) >= 0.0f) {
				quaternion.X = invAmount * quaternion1.X + amount * quaternion2.X;
				quaternion.Y = invAmount * quaternion1.Y + amount * quaternion2.Y;
				quaternion.Z = invAmount * quaternion1.Z + amount * quaternion2.Z;
				quaternion.W = invAmount * quaternion1.W + amount * quaternion2.W;
			}
			else {
				quaternion.X = invAmount * quaternion1.X - amount * quaternion2.X;
				quaternion.Y = invAmount * quaternion1.Y - amount * quaternion2.Y;
				quaternion.Z = invAmount * quaternion1.Z - amount * quaternion2.Z;
				quaternion.W = invAmount * quaternion1.W - amount * quaternion2.W;
			}

			quaternion.Normalize();
			return quaternion;
		}

		// Concatenates two Quaternions; the result represents the first rotation followed by the second rotation.
		[[nodiscard]] static constexpr Quaternion Concatenate(Quaternion value1, Quaternion value2) noexcept {
			const auto x1 = value2.X;
			const auto y1 = value2.Y;
			const auto z1 = value2.Z;
			const auto w1 = value2.W;
			const auto x2 = value1.X;
			const auto y2 = value1.Y;
			const auto z2 = value1.Z;
			const auto w2 = value1.W;
			const auto num1 = y1 * z2 - z1 * y2;
			const auto num2 = z1 * x2 - x1 * z2;
			const auto num3 = x1 * y2 - y1 * x2;
			const auto num4 = x1 * x2 + y1 * y2 + z1 * z2;
			return {
				(x1 * w2 + x2 * w1) + num1,
				(y1 * w2 + y2 * w1) + num2,
				(z1 * w2 + z2 * w1) + num3,
				w1 * w2 - num4
			};
		}

		// Flips the sign of each component of the quaternion.
		[[nodiscard]] static constexpr Quaternion Negate(Quaternion quaternion) noexcept {
			return { -quaternion.X, -quaternion.Y, -quaternion.Z, -quaternion.W };
		}

		// Adds two Quaternions.
		[[nodiscard]] static constexpr Quaternion Add(Quaternion quaternion1, Quaternion quaternion2) noexcept {
			return {
				quaternion1.X + quaternion2.X,
				quaternion1.Y + quaternion2.Y,
				quaternion1.Z + quaternion2.Z,
				quaternion1.W + quaternion2.W
			};
		}

		// Subtracts a quaternion from another quaternion.
		[[nodiscard]] static constexpr Quaternion Subtract(Quaternion quaternion1, Quaternion quaternion2) noexcept {
			return {
				quaternion1.X - quaternion2.X,
				quaternion1.Y - quaternion2.Y,
				quaternion1.Z - quaternion2.Z,
				quaternion1.W - quaternion2.W
			};
		}

		// Multiplies a quaternion by another quaternion.
		[[nodiscard]] static constexpr Quaternion Multiply(Quaternion quaternion1, Quaternion quaternion2) noexcept {
			const auto x1 = quaternion1.X;
			const auto y1 = quaternion1.Y;
			const auto z1 = quaternion1.Z;
			const auto w1 = quaternion1.W;
			const auto x2 = quaternion2.X;
			const auto y2 = quaternion2.Y;
			const auto z2 = quaternion2.Z;
			const auto w2 = quaternion2.W;
			const auto num1 = y1 * z2 - z1 * y2;
			const auto num2 = z1 * x2 - x1 * z2;
			const auto num3 = x1 * y2 - y1 * x2;
			const auto num4 = x1 * x2 + y1 * y2 + z1 * z2;
			return {
				(x1 * w2 + x2 * w1) + num1,
				(y1 * w2 + y2 * w1) + num2,
				(z1 * w2 + z2 * w1) + num3,
				w1 * w2 - num4
			};
		}

		// Multiplies a quaternion by a scalar.
		[[nodiscard]] static constexpr Quaternion Multiply(Quaternion quaternion1, float scaleFactor) noexcept {
			return {
				quaternion1.X * scaleFactor,
				quaternion1.Y * scaleFactor,
				quaternion1.Z * scaleFactor,
				quaternion1.W * scaleFactor
			};
		}

		// Divides a Quaternion by another Quaternion.
		[[nodiscard]] static constexpr Quaternion Divide(Quaternion quaternion1, Quaternion quaternion2) noexcept {
			const auto x = quaternion1.X;
			const auto y = quaternion1.Y;
			const auto z = quaternion1.Z;
			const auto w = quaternion1.W;
			const auto num1 = 1.0f / (quaternion2.X * quaternion2.X + quaternion2.Y * quaternion2.Y + quaternion2.Z * quaternion2.Z + quaternion2.W * quaternion2.W);
			const auto num2 = -quaternion2.X * num1;
			const auto num3 = -quaternion2.Y * num1;
			const auto num4 = -quaternion2.Z * num1;
			const auto num5 = quaternion2.W * num1;
			const auto num6 = y * num4 - z * num3;
			const auto num7 = z * num2 - x * num4;
			const auto num8 = x * num3 - y * num2;
			const auto num9 = x * num2 + y * num3 + z * num4;
			return {
				(x * num5 + num2 * w) + num6,
				(y * num5 + num3 * w) + num7,
				(z * num5 + num4 * w) + num8,
				w * num5 - num9
			};
		}

		[[nodiscard]] constexpr Quaternion operator-() const noexcept {
			return Quaternion::Negate(*this);
		}

		constexpr Quaternion& operator+=(Quaternion other) noexcept {
			X += other.X;
			Y += other.Y;
			Z += other.Z;
			W += other.W;
			return *this;
		}

		constexpr Quaternion& operator-=(Quaternion other) noexcept {
			X -= other.X;
			Y -= other.Y;
			Z -= other.Z;
			W -= other.W;
			return *this;
		}

		constexpr Quaternion& operator*=(Quaternion other) noexcept {
			*this = Multiply(*this, other);
			return *this;
		}

		constexpr Quaternion& operator*=(float factor) noexcept {
			X *= factor;
			Y *= factor;
			Z *= factor;
			W *= factor;
			return *this;
		}

		constexpr Quaternion& operator/=(Quaternion other) noexcept {
			*this = Divide(*this, other);
			return *this;
		}

		[[nodiscard]] constexpr friend Quaternion operator+(Quaternion q1, Quaternion q2) noexcept {
			return Quaternion::Add(q1, q2);
		}

		[[nodiscard]] constexpr friend Quaternion operator-(Quaternion q1, Quaternion q2) noexcept {
			return Quaternion::Subtract(q1, q2);
		}

		[[nodiscard]] constexpr friend Quaternion operator*(Quaternion q1, Quaternion q2) noexcept {
			return Quaternion::Multiply(q1, q2);
		}

		[[nodiscard]] constexpr friend Quaternion operator/(Quaternion q1, Quaternion q2) noexcept {
			return Quaternion::Divide(q1, q2);
		}

		[[nodiscard]] constexpr friend Quaternion operator*(Quaternion q1, float scaleValue) noexcept {
			return Quaternion::Multiply(q1, scaleValue);
		}

		[[nodiscard]] constexpr friend Quaternion operator*(float scaleValue, Quaternion q1) noexcept {
			return Quaternion::Multiply(q1, scaleValue);
		}

		[[nodiscard]] constexpr bool operator==(const Quaternion& other) const noexcept = default;
	};

	//////////////////////////////////////////////////////////////////
	// IMPLS														//
	//////////////////////////////////////////////////////////////////

	constexpr Vector2 Vector2::Transform(Vector2 position, Matrix const& matrix) noexcept {
		const auto posx = (position.X * matrix.M11 + position.Y * matrix.M21) + matrix.M41;
		const auto posy = (position.X * matrix.M12 + position.Y * matrix.M22) + matrix.M42;
		return { posx, posy };
	}

	constexpr Vector2 Vector2::TransformNormal(Vector2 normal, Matrix const& matrix) noexcept {
		const auto posx = normal.X * matrix.M11 + normal.Y * matrix.M21;
		const auto posy = normal.X * matrix.M12 + normal.Y * matrix.M22;
		return { posx, posy };
	}

	constexpr Vector2 Vector2::Transform(Vector2 value, Quaternion rotation) noexcept {
		const auto num1 = rotation.X + rotation.X;
		const auto num2 = rotation.Y + rotation.Y;
		const auto num3 = rotation.Z + rotation.Z;
		const auto num4 = rotation.W * num3;
		const auto num5 = rotation.X * num1;
		const auto num6 = rotation.X * num2;
		const auto num7 = rotation.Y * num2;
		const auto num8 = rotation.Z * num3;

		return {
			value.X * (1.0f - num7 - num8) + value.Y * (num6 - num4),
			value.X * (num6 + num4) + value.Y * (1.0f - num5 - num8)
		};
	}

	constexpr Vector3 Vector3::Transform(Vector3 position, Matrix const& matrix) noexcept {
		const auto num1 = (position.X * matrix.M11 + position.Y * matrix.M21 + position.Z * matrix.M31) + matrix.M41;
		const auto num2 = (position.X * matrix.M12 + position.Y * matrix.M22 + position.Z * matrix.M32) + matrix.M42;
		const auto num3 = (position.X * matrix.M13 + position.Y * matrix.M23 + position.Z * matrix.M33) + matrix.M43;
		return { num1, num2, num3 };
	}

	constexpr Vector3 Vector3::TransformNormal(Vector3 normal, Matrix const& matrix) noexcept {
		const auto num1 = normal.X * matrix.M11 + normal.Y * matrix.M21 + normal.Z * matrix.M31;
		const auto num2 = normal.X * matrix.M12 + normal.Y * matrix.M22 + normal.Z * matrix.M32;
		const auto num3 = normal.X * matrix.M13 + normal.Y * matrix.M23 + normal.Z * matrix.M33;
		return { num1, num2, num3 };
	}

	constexpr Vector4 Vector4::Transform(Vector2 position, Matrix const& matrix) noexcept {
		const auto num1 = (position.X * matrix.M11 + position.Y * matrix.M21) + matrix.M41;
		const auto num2 = (position.X * matrix.M12 + position.Y * matrix.M22) + matrix.M42;
		const auto num3 = (position.X * matrix.M13 + position.Y * matrix.M23) + matrix.M43;
		const auto num4 = (position.X * matrix.M14 + position.Y * matrix.M24) + matrix.M44;
		return { num1, num2, num3, num4 };
	}

	constexpr Vector4 Vector4::Transform(Vector3 position, Matrix const& matrix) noexcept {
		const auto num1 = (position.X * matrix.M11 + position.Y * matrix.M21 + position.Z * matrix.M31) + matrix.M41;
		const auto num2 = (position.X * matrix.M12 + position.Y * matrix.M22 + position.Z * matrix.M32) + matrix.M42;
		const auto num3 = (position.X * matrix.M13 + position.Y * matrix.M23 + position.Z * matrix.M33) + matrix.M43;
		const auto num4 = (position.X * matrix.M14 + position.Y * matrix.M24 + position.Z * matrix.M34) + matrix.M44;
		return { num1, num2, num3, num4 };
	}

	constexpr Vector4 Vector4::Transform(Vector4 vector, Matrix const& matrix) noexcept {
		const auto num1 = (vector.X * matrix.M11 + vector.Y * matrix.M21 + vector.Z * matrix.M31 + vector.W * matrix.M41);
		const auto num2 = (vector.X * matrix.M12 + vector.Y * matrix.M22 + vector.Z * matrix.M32 + vector.W * matrix.M42);
		const auto num3 = (vector.X * matrix.M13 + vector.Y * matrix.M23 + vector.Z * matrix.M33 + vector.W * matrix.M43);
		const auto num4 = (vector.X * matrix.M14 + vector.Y * matrix.M24 + vector.Z * matrix.M34 + vector.W * matrix.M44);
		return { num1, num2, num3, num4 };
	}

	struct _Matrix {
		static constexpr Matrix Identity = Matrix(
			1.0f, 0.0f, 0.0f, 0.0f,
			0.0f, 1.0f, 0.0f, 0.0f,
			0.0f, 0.0f, 1.0f, 0.0f,
			0.0f, 0.0f, 0.0f, 1.0f);
	};

	constexpr const Matrix& Xna::Matrix::Identity() noexcept {
		return _Matrix::Identity;
	}

	constexpr bool Matrix::Decompose(Vector3& scale, Quaternion& rotation, Vector3& translation) const noexcept {
		constexpr float EPSILON = 1e-6f;

		// Translation (4th row in XNA)
		translation.X = M41;
		translation.Y = M42;
		translation.Z = M43;

		// Scale (length of each basis vector in rows 1, 2, and 3)
		auto sx = MathHelper::Sqrt(M11 * M11 + M12 * M12 + M13 * M13);
		auto sy = MathHelper::Sqrt(M21 * M21 + M22 * M22 + M23 * M23);
		auto sz = MathHelper::Sqrt(M31 * M31 + M32 * M32 + M33 * M33);

		// If any scale is zero (or nearly zero), it is not possible to extract the rotation.
		if (sx < EPSILON || sy < EPSILON || sz < EPSILON) {
			scale = { sx, sy, sz };
			rotation = { 0.0f, 0.0f, 0.0f, 1.0f };
			return false;
		}

		//Check the determinant of the 3x3 submatrix to account for mirroring (negative scaling)
		const float det =
			M11 * (M22 * M33 - M23 * M32) -
			M12 * (M21 * M33 - M23 * M31) +
			M13 * (M21 * M32 - M22 * M31);

		if (det < 0.0f) {
			sx = -sx;
		}

		scale.X = sx;
		scale.Y = sy;
		scale.Z = sz;

		// Normalizes the 3x3 submatrix to isolate pure rotation
		const auto invSx = 1.0f / sx;
		const auto invSy = 1.0f / sy;
		const auto invSz = 1.0f / sz;

		const auto r11 = M11 * invSx, r12 = M12 * invSx, r13 = M13 * invSx;
		const auto r21 = M21 * invSy, r22 = M22 * invSy, r23 = M23 * invSy;
		const auto r31 = M31 * invSz, r32 = M32 * invSz, r33 = M33 * invSz;

		// Converts a 3x3 rotation matrix to a Quaternion (XNA / CreateFromRotationMatrix convention)
		const float trace = r11 + r22 + r33;

		if (trace > 0.0f) {
			const auto s = MathHelper::Sqrt(trace + 1.0f);
			rotation.W = s * 0.5f;
			const auto invS = 0.5f / s;
			rotation.X = (r23 - r32) * invS;
			rotation.Y = (r31 - r13) * invS;
			rotation.Z = (r12 - r21) * invS;
		}
		else if (r11 >= r22 && r11 >= r33) {
			const auto s = MathHelper::Sqrt(1.0f + r11 - r22 - r33);
			const auto invS = 0.5f / s;
			rotation.X = 0.5f * s;
			rotation.Y = (r12 + r21) * invS;
			rotation.Z = (r13 + r31) * invS;
			rotation.W = (r23 - r32) * invS;
		}
		else if (r22 > r33) {
			const auto s = MathHelper::Sqrt(1.0f + r22 - r11 - r33);
			const auto invS = 0.5f / s;
			rotation.X = (r21 + r12) * invS;
			rotation.Y = 0.5f * s;
			rotation.Z = (r32 + r23) * invS;
			rotation.W = (r31 - r13) * invS;
		}
		else {
			const auto s = MathHelper::Sqrt(1.0f + r33 - r11 - r22);
			const auto invS = 0.5f / s;
			rotation.X = (r31 + r13) * invS;
			rotation.Y = (r32 + r23) * invS;
			rotation.Z = 0.5f * s;
			rotation.W = (r12 - r21) * invS;
		}

		return true;
	}

	constexpr void Vector2::Transform(
		std::span<const Vector2> sourceArray,
		const Matrix& matrix,
		std::span<Vector2> destinationArray) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(destinationArray.size() >= sourceArray.size() && "Not enough target size");

		for (std::size_t index = 0; index < sourceArray.size(); ++index) {
			const float x = sourceArray[index].X;
			const float y = sourceArray[index].Y;

			destinationArray[index].X = (x * matrix.M11) + (y * matrix.M21) + matrix.M41;
			destinationArray[index].Y = (x * matrix.M12) + (y * matrix.M22) + matrix.M42;
		}
	}

	constexpr void Vector2::Transform(
		std::span<const Vector2> sourceArray,
		std::size_t sourceIndex,
		Matrix const& matrix,
		std::span<Vector2> destinationArray,
		std::size_t destinationIndex,
		std::size_t length) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(sourceArray.size() >= sourceIndex + length && "Not enough source size");
		assert(destinationArray.size() >= destinationIndex + length && "Not enough target size");

		for (; length > 0; --length) {
			const float x = sourceArray[sourceIndex].X;
			const float y = sourceArray[sourceIndex].Y;

			destinationArray[destinationIndex].X = x * matrix.M11 + y * matrix.M21 + matrix.M41;
			destinationArray[destinationIndex].Y = x * matrix.M12 + y * matrix.M22 + matrix.M42;

			++sourceIndex;
			++destinationIndex;
		}
	}

	constexpr void Vector2::TransformNormal(
		std::span<const Vector2> sourceArray,
		const Matrix& matrix,
		std::span<Vector2> destinationArray) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(destinationArray.size() >= sourceArray.size() && "Not enough target size");

		for (std::size_t index = 0; index < sourceArray.size(); ++index) {
			const float x = sourceArray[index].X;
			const float y = sourceArray[index].Y;

			destinationArray[index].X = (x * matrix.M11) + (y * matrix.M21);
			destinationArray[index].Y = (x * matrix.M12) + (y * matrix.M22);
		}
	}

	constexpr void Vector2::TransformNormal(
		std::span<const Vector2> sourceArray,
		std::size_t sourceIndex,
		const Matrix& matrix,
		std::span<Vector2> destinationArray,
		std::size_t destinationIndex,
		std::size_t length) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(sourceArray.size() >= sourceIndex + length && "Not enough source size");
		assert(destinationArray.size() >= destinationIndex + length && "Not enough target size");

		for (; length > 0; --length) {
			const float x = sourceArray[sourceIndex].X;
			const float y = sourceArray[sourceIndex].Y;

			destinationArray[destinationIndex].X = (x * matrix.M11) + (y * matrix.M21);
			destinationArray[destinationIndex].Y = (x * matrix.M12) + (y * matrix.M22);

			++sourceIndex;
			++destinationIndex;
		}
	}

	constexpr void Vector3::Transform(
		std::span<const Vector3> sourceArray,
		const Matrix& matrix,
		std::span<Vector3> destinationArray) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(destinationArray.size() >= sourceArray.size() && "Not enough target size");

		for (std::size_t index = 0; index < sourceArray.size(); ++index) {
			const float x = sourceArray[index].X;
			const float y = sourceArray[index].Y;
			const float z = sourceArray[index].Z;

			destinationArray[index].X = (x * matrix.M11) + (y * matrix.M21) + (z * matrix.M31) + matrix.M41;
			destinationArray[index].Y = (x * matrix.M12) + (y * matrix.M22) + (z * matrix.M32) + matrix.M42;
			destinationArray[index].Z = (x * matrix.M13) + (y * matrix.M23) + (z * matrix.M33) + matrix.M43;
		}
	}

	constexpr void Vector3::Transform(
		std::span<const Vector3> sourceArray,
		std::size_t sourceIndex,
		const Matrix& matrix,
		std::span<Vector3> destinationArray,
		std::size_t destinationIndex,
		std::size_t length) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(sourceArray.size() >= sourceIndex + length && "Not enough source size");
		assert(destinationArray.size() >= destinationIndex + length && "Not enough target size");

		for (; length > 0; --length) {
			const float x = sourceArray[sourceIndex].X;
			const float y = sourceArray[sourceIndex].Y;
			const float z = sourceArray[sourceIndex].Z;

			destinationArray[destinationIndex].X = (x * matrix.M11) + (y * matrix.M21) + (z * matrix.M31) + matrix.M41;
			destinationArray[destinationIndex].Y = (x * matrix.M12) + (y * matrix.M22) + (z * matrix.M32) + matrix.M42;
			destinationArray[destinationIndex].Z = (x * matrix.M13) + (y * matrix.M23) + (z * matrix.M33) + matrix.M43;

			++sourceIndex;
			++destinationIndex;
		}
	}

	constexpr void Vector3::TransformNormal(
		std::span<const Vector3> sourceArray,
		const Matrix& matrix,
		std::span<Vector3> destinationArray) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(destinationArray.size() >= sourceArray.size() && "Not enough target size");

		for (std::size_t index = 0; index < sourceArray.size(); ++index) {
			const float x = sourceArray[index].X;
			const float y = sourceArray[index].Y;
			const float z = sourceArray[index].Z;

			destinationArray[index].X = (x * matrix.M11) + (y * matrix.M21) + (z * matrix.M31);
			destinationArray[index].Y = (x * matrix.M12) + (y * matrix.M22) + (z * matrix.M32);
			destinationArray[index].Z = (x * matrix.M13) + (y * matrix.M23) + (z * matrix.M33);
		}
	}

	constexpr void Vector3::TransformNormal(
		std::span<const Vector3> sourceArray,
		std::size_t sourceIndex,
		const Matrix& matrix,
		std::span<Vector3> destinationArray,
		std::size_t destinationIndex,
		std::size_t length) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(sourceArray.size() >= sourceIndex + length && "Not enough source size");
		assert(destinationArray.size() >= destinationIndex + length && "Not enough target size");

		for (; length > 0; --length) {
			const float x = sourceArray[sourceIndex].X;
			const float y = sourceArray[sourceIndex].Y;
			const float z = sourceArray[sourceIndex].Z;

			destinationArray[destinationIndex].X = (x * matrix.M11) + (y * matrix.M21) + (z * matrix.M31);
			destinationArray[destinationIndex].Y = (x * matrix.M12) + (y * matrix.M22) + (z * matrix.M32);
			destinationArray[destinationIndex].Z = (x * matrix.M13) + (y * matrix.M23) + (z * matrix.M33);

			++sourceIndex;
			++destinationIndex;
		}
	}

	constexpr void Vector4::Transform(
		std::span<const Vector4> sourceArray,
		const Matrix& matrix,
		std::span<Vector4> destinationArray) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(destinationArray.size() >= sourceArray.size() && "Not enough target size");

		for (std::size_t index = 0; index < sourceArray.size(); ++index) {
			const float x = sourceArray[index].X;
			const float y = sourceArray[index].Y;
			const float z = sourceArray[index].Z;
			const float w = sourceArray[index].W;

			destinationArray[index].X = (x * matrix.M11) + (y * matrix.M21) + (z * matrix.M31) + (w * matrix.M41);
			destinationArray[index].Y = (x * matrix.M12) + (y * matrix.M22) + (z * matrix.M32) + (w * matrix.M42);
			destinationArray[index].Z = (x * matrix.M13) + (y * matrix.M23) + (z * matrix.M33) + (w * matrix.M43);
			destinationArray[index].W = (x * matrix.M14) + (y * matrix.M24) + (z * matrix.M34) + (w * matrix.M44);
		}
	}

	constexpr void Vector4::Transform(
		std::span<const Vector4> sourceArray,
		std::size_t sourceIndex,
		const Matrix& matrix,
		std::span<Vector4> destinationArray,
		std::size_t destinationIndex,
		std::size_t length) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(sourceArray.size() >= sourceIndex + length && "Not enough source size");
		assert(destinationArray.size() >= destinationIndex + length && "Not enough target size");

		for (; length > 0; --length) {
			const float x = sourceArray[sourceIndex].X;
			const float y = sourceArray[sourceIndex].Y;
			const float z = sourceArray[sourceIndex].Z;
			const float w = sourceArray[sourceIndex].W;

			destinationArray[destinationIndex].X = (x * matrix.M11) + (y * matrix.M21) + (z * matrix.M31) + (w * matrix.M41);
			destinationArray[destinationIndex].Y = (x * matrix.M12) + (y * matrix.M22) + (z * matrix.M32) + (w * matrix.M42);
			destinationArray[destinationIndex].Z = (x * matrix.M13) + (y * matrix.M23) + (z * matrix.M33) + (w * matrix.M43);
			destinationArray[destinationIndex].W = (x * matrix.M14) + (y * matrix.M24) + (z * matrix.M34) + (w * matrix.M44);

			++sourceIndex;
			++destinationIndex;
		}
	}

	constexpr Vector3 Vector3::Transform(Vector3 value, Quaternion rotation) noexcept {
		const auto num1 = rotation.X + rotation.X;
		const auto num2 = rotation.Y + rotation.Y;
		const auto num3 = rotation.Z + rotation.Z;
		const auto num4 = rotation.W * num1;
		const auto num5 = rotation.W * num2;
		const auto num6 = rotation.W * num3;
		const auto num7 = rotation.X * num1;
		const auto num8 = rotation.X * num2;
		const auto num9 = rotation.X * num3;
		const auto num10 = rotation.Y * num2;
		const auto num11 = rotation.Y * num3;
		const auto num12 = rotation.Z * num3;
		return {
			(value.X * (1.0f - num10 - num12) + value.Y * (num8 - num6) + value.Z * (num9 + num5)),
			(value.X * (num8 + num6) + value.Y * (1.0f - num7 - num12) + value.Z * (num11 - num4)),
			(value.X * (num9 - num5) + value.Y * (num11 + num4) + value.Z * (1.0f - num7 - num10))
		};
	}

	constexpr Vector4 Vector4::Transform(Vector2 value, Quaternion rotation) noexcept {
		const auto num1 = rotation.X + rotation.X;
		const auto num2 = rotation.Y + rotation.Y;
		const auto num3 = rotation.Z + rotation.Z;
		const auto num4 = rotation.W * num1;
		const auto num5 = rotation.W * num2;
		const auto num6 = rotation.W * num3;
		const auto num7 = rotation.X * num1;
		const auto num8 = rotation.X * num2;
		const auto num9 = rotation.X * num3;
		const auto num10 = rotation.Y * num2;
		const auto num11 = rotation.Y * num3;
		const auto num12 = rotation.Z * num3;
		return {
			(value.X * (1.0f - num10 - num12) + value.Y * (num8 - num6)),
			(value.X * (num8 + num6) + value.Y * (1.0f - num7 - num12)),
			(value.X * (num9 - num5) + value.Y * (num11 + num4)),
			1.0f
		};
	}

	constexpr Vector4 Vector4::Transform(Vector3 value, Quaternion rotation) noexcept {
		const auto num1 = rotation.X + rotation.X;
		const auto num2 = rotation.Y + rotation.Y;
		const auto num3 = rotation.Z + rotation.Z;
		const auto num4 = rotation.W * num1;
		const auto num5 = rotation.W * num2;
		const auto num6 = rotation.W * num3;
		const auto num7 = rotation.X * num1;
		const auto num8 = rotation.X * num2;
		const auto num9 = rotation.X * num3;
		const auto num10 = rotation.Y * num2;
		const auto num11 = rotation.Y * num3;
		const auto num12 = rotation.Z * num3;
		return {
			(value.X * (1.0f - num10 - num12) + value.Y * (num8 - num6) + value.Z * (num9 + num5)),
			(value.X * (num8 + num6) + value.Y * (1.0f - num7 - num12) + value.Z * (num11 - num4)),
			(value.X * (num9 - num5) + value.Y * (num11 + num4) + value.Z * (1.0f - num7 - num10)),
			1.0f
		};
	}

	constexpr Matrix Matrix::CreateFromQuaternion(Quaternion quaternion) noexcept {
		const auto num1 = quaternion.X * quaternion.X;
		const auto num2 = quaternion.Y * quaternion.Y;
		const auto num3 = quaternion.Z * quaternion.Z;
		const auto num4 = quaternion.X * quaternion.Y;
		const auto num5 = quaternion.Z * quaternion.W;
		const auto num6 = quaternion.Z * quaternion.X;
		const auto num7 = quaternion.Y * quaternion.W;
		const auto num8 = quaternion.Y * quaternion.Z;
		const auto num9 = quaternion.X * quaternion.W;
		Matrix fromQuaternion;
		fromQuaternion.M11 = (1.0f - 2.0f * (num2 + num3));
		fromQuaternion.M12 = (2.0f * (num4 + num5));
		fromQuaternion.M13 = (2.0f * (num6 - num7));
		fromQuaternion.M21 = (2.0f * (num4 - num5));
		fromQuaternion.M22 = (1.0f - 2.0f * (num3 + num1));
		fromQuaternion.M23 = (2.0f * (num8 + num9));
		fromQuaternion.M31 = (2.0f * (num6 + num7));
		fromQuaternion.M32 = (2.0f * (num8 - num9));
		fromQuaternion.M33 = (1.0f - 2.0f * (num2 + num1));
		fromQuaternion.M44 = 1.0f;
		return fromQuaternion;
	}

	constexpr Matrix Matrix::Transform(Matrix const& value, Quaternion rotation) noexcept {
		const auto num1 = rotation.X + rotation.X;
		const auto num2 = rotation.Y + rotation.Y;
		const auto num3 = rotation.Z + rotation.Z;
		const auto num4 = rotation.W * num1;
		const auto num5 = rotation.W * num2;
		const auto num6 = rotation.W * num3;
		const auto num7 = rotation.X * num1;
		const auto num8 = rotation.X * num2;
		const auto num9 = rotation.X * num3;
		const auto num10 = rotation.Y * num2;
		const auto num11 = rotation.Y * num3;
		const auto num12 = rotation.Z * num3;
		const auto num13 = 1.0f - num10 - num12;
		const auto num14 = num8 - num6;
		const auto num15 = num9 + num5;
		const auto num16 = num8 + num6;
		const auto num17 = 1.0f - num7 - num12;
		const auto num18 = num11 - num4;
		const auto num19 = num9 - num5;
		const auto num20 = num11 + num4;
		const auto num21 = 1.0f - num7 - num10;
		Matrix matrix;
		matrix.M11 = (value.M11 * num13 + value.M12 * num14 + value.M13 * num15);
		matrix.M12 = (value.M11 * num16 + value.M12 * num17 + value.M13 * num18);
		matrix.M13 = (value.M11 * num19 + value.M12 * num20 + value.M13 * num21);
		matrix.M14 = value.M14;
		matrix.M21 = (value.M21 * num13 + value.M22 * num14 + value.M23 * num15);
		matrix.M22 = (value.M21 * num16 + value.M22 * num17 + value.M23 * num18);
		matrix.M23 = (value.M21 * num19 + value.M22 * num20 + value.M23 * num21);
		matrix.M24 = value.M24;
		matrix.M31 = (value.M31 * num13 + value.M32 * num14 + value.M33 * num15);
		matrix.M32 = (value.M31 * num16 + value.M32 * num17 + value.M33 * num18);
		matrix.M33 = (value.M31 * num19 + value.M32 * num20 + value.M33 * num21);
		matrix.M34 = value.M34;
		matrix.M41 = (value.M41 * num13 + value.M42 * num14 + value.M43 * num15);
		matrix.M42 = (value.M41 * num16 + value.M42 * num17 + value.M43 * num18);
		matrix.M43 = (value.M41 * num19 + value.M42 * num20 + value.M43 * num21);
		matrix.M44 = value.M44;
		return matrix;
	}

	constexpr Matrix Matrix::CreateFromYawPitchRoll(float yaw, float pitch, float roll) noexcept {
		const auto result1 = Quaternion::CreateFromYawPitchRoll(yaw, pitch, roll);
		return Matrix::CreateFromQuaternion(result1);
	}

	constexpr void Vector2::Transform(
		std::span<const Vector2> sourceArray,
		const Quaternion& rotation,
		std::span<Vector2> destinationArray) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(destinationArray.size() >= sourceArray.size() && "Not enough target size");

		const float num1 = rotation.X + rotation.X;
		const float num2 = rotation.Y + rotation.Y;
		const float num3 = rotation.Z + rotation.Z;
		const float num4 = rotation.W * num3;
		const float num5 = rotation.X * num1;
		const float num6 = rotation.X * num2;
		const float num7 = rotation.Y * num2;
		const float num8 = rotation.Z * num3;

		const float num9 = 1.0f - num7 - num8;
		const float num10 = num6 - num4;
		const float num11 = num6 + num4;
		const float num12 = 1.0f - num5 - num8;

		for (std::size_t index = 0; index < sourceArray.size(); ++index) {
			const float x = sourceArray[index].X;
			const float y = sourceArray[index].Y;

			destinationArray[index].X = (x * num9) + (y * num10);
			destinationArray[index].Y = (x * num11) + (y * num12);
		}
	}

	constexpr void Vector2::Transform(
		std::span<const Vector2> sourceArray,
		std::size_t sourceIndex,
		const Quaternion& rotation,
		std::span<Vector2> destinationArray,
		std::size_t destinationIndex,
		std::size_t length) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(sourceArray.size() >= sourceIndex + length && "Not enough source size");
		assert(destinationArray.size() >= destinationIndex + length && "Not enough target size");

		const float num1 = rotation.X + rotation.X;
		const float num2 = rotation.Y + rotation.Y;
		const float num3 = rotation.Z + rotation.Z;
		const float num4 = rotation.W * num3;
		const float num5 = rotation.X * num1;
		const float num6 = rotation.X * num2;
		const float num7 = rotation.Y * num2;
		const float num8 = rotation.Z * num3;

		const float num9 = 1.0f - num7 - num8;
		const float num10 = num6 - num4;
		const float num11 = num6 + num4;
		const float num12 = 1.0f - num5 - num8;

		for (; length > 0; --length) {
			const float x = sourceArray[sourceIndex].X;
			const float y = sourceArray[sourceIndex].Y;

			destinationArray[destinationIndex].X = (x * num9) + (y * num10);
			destinationArray[destinationIndex].Y = (x * num11) + (y * num12);

			++sourceIndex;
			++destinationIndex;
		}
	}

	constexpr void Vector3::Transform(
		std::span<const Vector3> sourceArray,
		const Quaternion& rotation,
		std::span<Vector3> destinationArray) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(destinationArray.size() >= sourceArray.size() && "Not enough target size");

		const float num1 = rotation.X + rotation.X;
		const float num2 = rotation.Y + rotation.Y;
		const float num3 = rotation.Z + rotation.Z;
		const float num4 = rotation.W * num1;
		const float num5 = rotation.W * num2;
		const float num6 = rotation.W * num3;
		const float num7 = rotation.X * num1;
		const float num8 = rotation.X * num2;
		const float num9 = rotation.X * num3;
		const float num10 = rotation.Y * num2;
		const float num11 = rotation.Y * num3;
		const float num12 = rotation.Z * num3;

		const float num13 = 1.0f - num10 - num12;
		const float num14 = num8 - num6;
		const float num15 = num9 + num5;
		const float num16 = num8 + num6;
		const float num17 = 1.0f - num7 - num12;
		const float num18 = num11 - num4;
		const float num19 = num9 - num5;
		const float num20 = num11 + num4;
		const float num21 = 1.0f - num7 - num10;

		for (std::size_t index = 0; index < sourceArray.size(); ++index) {
			const float x = sourceArray[index].X;
			const float y = sourceArray[index].Y;
			const float z = sourceArray[index].Z;

			destinationArray[index].X = (x * num13) + (y * num14) + (z * num15);
			destinationArray[index].Y = (x * num16) + (y * num17) + (z * num18);
			destinationArray[index].Z = (x * num19) + (y * num20) + (z * num21);
		}
	}

	constexpr void Vector3::Transform(
		std::span<const Vector3> sourceArray,
		std::size_t sourceIndex,
		const Quaternion& rotation,
		std::span<Vector3> destinationArray,
		std::size_t destinationIndex,
		std::size_t length) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(sourceArray.size() >= sourceIndex + length && "Not enough source size");
		assert(destinationArray.size() >= destinationIndex + length && "Not enough target size");

		const float num1 = rotation.X + rotation.X;
		const float num2 = rotation.Y + rotation.Y;
		const float num3 = rotation.Z + rotation.Z;
		const float num4 = rotation.W * num1;
		const float num5 = rotation.W * num2;
		const float num6 = rotation.W * num3;
		const float num7 = rotation.X * num1;
		const float num8 = rotation.X * num2;
		const float num9 = rotation.X * num3;
		const float num10 = rotation.Y * num2;
		const float num11 = rotation.Y * num3;
		const float num12 = rotation.Z * num3;

		const float num13 = 1.0f - num10 - num12;
		const float num14 = num8 - num6;
		const float num15 = num9 + num5;
		const float num16 = num8 + num6;
		const float num17 = 1.0f - num7 - num12;
		const float num18 = num11 - num4;
		const float num19 = num9 - num5;
		const float num20 = num11 + num4;
		const float num21 = 1.0f - num7 - num10;

		for (; length > 0; --length) {
			const float x = sourceArray[sourceIndex].X;
			const float y = sourceArray[sourceIndex].Y;
			const float z = sourceArray[sourceIndex].Z;

			destinationArray[destinationIndex].X = (x * num13) + (y * num14) + (z * num15);
			destinationArray[destinationIndex].Y = (x * num16) + (y * num17) + (z * num18);
			destinationArray[destinationIndex].Z = (x * num19) + (y * num20) + (z * num21);

			++sourceIndex;
			++destinationIndex;
		}
	}

	constexpr void Vector4::Transform(
		std::span<const Vector4> sourceArray,
		const Quaternion& rotation,
		std::span<Vector4> destinationArray) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(destinationArray.size() >= sourceArray.size() && "Not enough target size");

		const float num1 = rotation.X + rotation.X;
		const float num2 = rotation.Y + rotation.Y;
		const float num3 = rotation.Z + rotation.Z;
		const float num4 = rotation.W * num1;
		const float num5 = rotation.W * num2;
		const float num6 = rotation.W * num3;
		const float num7 = rotation.X * num1;
		const float num8 = rotation.X * num2;
		const float num9 = rotation.X * num3;
		const float num10 = rotation.Y * num2;
		const float num11 = rotation.Y * num3;
		const float num12 = rotation.Z * num3;

		const float num13 = 1.0f - num10 - num12;
		const float num14 = num8 - num6;
		const float num15 = num9 + num5;
		const float num16 = num8 + num6;
		const float num17 = 1.0f - num7 - num12;
		const float num18 = num11 - num4;
		const float num19 = num9 - num5;
		const float num20 = num11 + num4;
		const float num21 = 1.0f - num7 - num10;

		for (std::size_t index = 0; index < sourceArray.size(); ++index) {
			const float x = sourceArray[index].X;
			const float y = sourceArray[index].Y;
			const float z = sourceArray[index].Z;

			destinationArray[index].X = (x * num13) + (y * num14) + (z * num15);
			destinationArray[index].Y = (x * num16) + (y * num17) + (z * num18);
			destinationArray[index].Z = (x * num19) + (y * num20) + (z * num21);
			destinationArray[index].W = sourceArray[index].W;
		}
	}

	constexpr void Vector4::Transform(
		std::span<const Vector4> sourceArray,
		std::size_t sourceIndex,
		const Quaternion& rotation,
		std::span<Vector4> destinationArray,
		std::size_t destinationIndex,
		std::size_t length) noexcept {
		assert(sourceArray.data() != nullptr && "sourceArray cannot be null");
		assert(destinationArray.data() != nullptr && "destinationArray cannot be null");
		assert(sourceArray.size() >= sourceIndex + length && "Not enough source size");
		assert(destinationArray.size() >= destinationIndex + length && "Not enough target size");

		const float num1 = rotation.X + rotation.X;
		const float num2 = rotation.Y + rotation.Y;
		const float num3 = rotation.Z + rotation.Z;
		const float num4 = rotation.W * num1;
		const float num5 = rotation.W * num2;
		const float num6 = rotation.W * num3;
		const float num7 = rotation.X * num1;
		const float num8 = rotation.X * num2;
		const float num9 = rotation.X * num3;
		const float num10 = rotation.Y * num2;
		const float num11 = rotation.Y * num3;
		const float num12 = rotation.Z * num3;

		const float num13 = 1.0f - num10 - num12;
		const float num14 = num8 - num6;
		const float num15 = num9 + num5;
		const float num16 = num8 + num6;
		const float num17 = 1.0f - num7 - num12;
		const float num18 = num11 - num4;
		const float num19 = num9 - num5;
		const float num20 = num11 + num4;
		const float num21 = 1.0f - num7 - num10;

		for (; length > 0; --length) {
			const float x = sourceArray[sourceIndex].X;
			const float y = sourceArray[sourceIndex].Y;
			const float z = sourceArray[sourceIndex].Z;
			const float w = sourceArray[sourceIndex].W;

			destinationArray[destinationIndex].X = (x * num13) + (y * num14) + (z * num15);
			destinationArray[destinationIndex].Y = (x * num16) + (y * num17) + (z * num18);
			destinationArray[destinationIndex].Z = (x * num19) + (y * num20) + (z * num21);
			destinationArray[destinationIndex].W = w;

			++sourceIndex;
			++destinationIndex;
		}
	}
}

//////////////////////////////////////////////////////////////////
// VOLUME														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	struct Plane;
	struct BoundingFrustum;
	struct BoundingBox;
	struct BoundingSphere;
	struct Ray;

	//////////////////////////////////////////////////////////////////
	// ENUMS														//
	//////////////////////////////////////////////////////////////////

	//Indicates the extent to which bounding volumes intersect or contain one another. 
	enum class ContainmentType {
		//Indicates there is no overlap between the bounding volumes.
		Disjoint,
		//Indicates that one bounding volume completely contains the other.
		Contains,
		//Indicates that the bounding volumes partially overlap.
		Intersects,
	};

	//Describes the intersection between a plane and a bounding volume.
	enum class PlaneIntersectionType {
		//There is no intersection, and the bounding volume is in the positive half-space of the Plane.
		Front,
		//There is no intersection, and the bounding volume is in the negative half - space of the Plane.
		Back,
		//The Plane is intersected.
		Intersecting,
	};


	//////////////////////////////////////////////////////////////////
	// PLANE														//
	//////////////////////////////////////////////////////////////////

	//Defines a plane. 
	struct Plane final {
		//The normal vector of the Plane.
		Vector3 Normal{ 0 };
		//The distance of the Plane along its normal from the origin. 
		float D{ 0 };

		//Creates an instance of Plane.
		constexpr Plane() noexcept = default;

		//Creates an instance of Plane.
		constexpr Plane(float a, float b, float c, float d) noexcept : Normal({ a,b,c }), D(d) {}

		//Creates an instance of Plane.
		constexpr Plane(Vector3 normal, float d) noexcept : Normal(normal), D(d) {}

		//Creates an instance of Plane.
		constexpr Plane(Vector4 value) noexcept : Normal({ value.X, value.Y, value.Z }), D(value.W) {}

		//Creates an instance of Plane.
		constexpr Plane(Vector3 point1, Vector3 point2, Vector3 point3) noexcept {
			const auto num1 = point2.X - point1.X;
			const auto num2 = point2.Y - point1.Y;
			const auto num3 = point2.Z - point1.Z;
			const auto num4 = point3.X - point1.X;
			const auto num5 = point3.Y - point1.Y;
			const auto num6 = point3.Z - point1.Z;
			const auto num7 = (num2 * num6 - num3 * num5);
			const auto num8 = (num3 * num4 - num1 * num6);
			const auto num9 = (num1 * num5 - num2 * num4);

			const auto lengthSq = num7 * num7 + num8 * num8 + num9 * num9;
			if (lengthSq <= std::numeric_limits<float>::epsilon()) {
				Normal = Vector3{ 0.0f, 0.0f, 0.0f };
				D = 0.0f;
				return;
			}

			const auto invLength = 1.0f / MathHelper::Sqrt(lengthSq);
			Normal.X = num7 * invLength;
			Normal.Y = num8 * invLength;
			Normal.Z = num9 * invLength;
			D = -(Normal.X * point1.X + Normal.Y * point1.Y + Normal.Z * point1.Z);
		}

		//Changes the coefficients of the Normal vector of a Plane to make it of unit length. 
		constexpr void Normalize() noexcept {
			const auto d = (Normal.X * Normal.X + Normal.Y * Normal.Y + Normal.Z * Normal.Z);

			// Se ja esta normalizado (|d - 1| < epsilon) ou se a normal e nula (d <= epsilon), nao divide
			if (MathHelper::Abs(d - 1.0f) < std::numeric_limits<float>::epsilon() ||
				d <= std::numeric_limits<float>::epsilon()) {
				return;
			}

			const auto num = 1.0f / MathHelper::Sqrt(d);

			Normal.X *= num;
			Normal.Y *= num;
			Normal.Z *= num;
			D *= num;
		}

		//Changes the coefficients of the Normal vector of a Plane to make it of unit length. 
		[[nodiscard]] static constexpr Plane Normalize(Plane value) noexcept {
			value.Normalize();
			return value;
		}

		//Transforms a normalized Plane by a Matrix or Quaternion.
		[[nodiscard]] static constexpr Plane Transform(Plane plane, Matrix const& matrix) noexcept {
			Matrix result = Matrix::Invert(matrix);
			const auto x = plane.Normal.X;
			const auto y = plane.Normal.Y;
			const auto z = plane.Normal.Z;
			const auto d = plane.D;
			Plane plane1;
			plane1.Normal.X = (x * result.M11 + y * result.M12 + z * result.M13 + d * result.M14);
			plane1.Normal.Y = (x * result.M21 + y * result.M22 + z * result.M23 + d * result.M24);
			plane1.Normal.Z = (x * result.M31 + y * result.M32 + z * result.M33 + d * result.M34);
			plane1.D = (x * result.M41 + y * result.M42 + z * result.M43 + d * result.M44);
			return plane1;
		}

		//Transforms a normalized Plane by a Matrix or Quaternion.
		[[nodiscard]] static constexpr Plane Transform(Plane plane, Quaternion const& rotation) noexcept {
			const auto num1 = rotation.X + rotation.X;
			const auto num2 = rotation.Y + rotation.Y;
			const auto num3 = rotation.Z + rotation.Z;
			const auto num4 = rotation.W * num1;
			const auto num5 = rotation.W * num2;
			const auto num6 = rotation.W * num3;
			const auto num7 = rotation.X * num1;
			const auto num8 = rotation.X * num2;
			const auto num9 = rotation.X * num3;
			const auto num10 = rotation.Y * num2;
			const auto num11 = rotation.Y * num3;
			const auto num12 = rotation.Z * num3;
			const auto num13 = 1.0f - num10 - num12;
			const auto num14 = num8 - num6;
			const auto num15 = num9 + num5;
			const auto num16 = num8 + num6;
			const auto num17 = 1.0f - num7 - num12;
			const auto num18 = num11 - num4;
			const auto num19 = num9 - num5;
			const auto num20 = num11 + num4;
			const auto num21 = 1.0f - num7 - num10;
			const auto x = plane.Normal.X;
			const auto y = plane.Normal.Y;
			const auto z = plane.Normal.Z;
			Plane plane1;
			plane1.Normal.X = (x * num13 + y * num14 + z * num15);
			plane1.Normal.Y = (x * num16 + y * num17 + z * num18);
			plane1.Normal.Z = (x * num19 + y * num20 + z * num21);
			plane1.D = plane.D;
			return plane1;
		}

		//Calculates the dot product of a specified Vector4 and this Plane.
		[[nodiscard]] constexpr float Dot(Vector4 value) const noexcept {
			return (Normal.X * value.X + Normal.Y * value.Y + Normal.Z * value.Z + D * value.W);
		}

		//Returns the dot product of a specified Vector3 and the Normal vector of this Plane plus the D constant value of the Plane.
		[[nodiscard]] constexpr float DotCoordinate(Vector3 value) const noexcept {
			return (Normal.X * value.X + Normal.Y * value.Y + Normal.Z * value.Z) + D;
		}
		//Returns the dot product of a specified Vector3 and the Normal vector of this Plane. 
		[[nodiscard]] constexpr float DotNormal(Vector3 value) const noexcept {
			return (Normal.X * value.X + Normal.Y * value.Y + Normal.Z * value.Z);
		}

		[[nodiscard]] static constexpr Matrix CreateShadow(Vector3 lightDirection, Plane plane) noexcept {
			const auto result = Plane::Normalize(plane);
			const auto num1 = (result.Normal.X * lightDirection.X + result.Normal.Y * lightDirection.Y + result.Normal.Z * lightDirection.Z);
			const auto num2 = -result.Normal.X;
			const auto num3 = -result.Normal.Y;
			const auto num4 = -result.Normal.Z;
			const auto num5 = -result.D;
			Matrix shadow;
			shadow.M11 = num2 * lightDirection.X + num1;
			shadow.M21 = num3 * lightDirection.X;
			shadow.M31 = num4 * lightDirection.X;
			shadow.M41 = num5 * lightDirection.X;
			shadow.M12 = num2 * lightDirection.Y;
			shadow.M22 = num3 * lightDirection.Y + num1;
			shadow.M32 = num4 * lightDirection.Y;
			shadow.M42 = num5 * lightDirection.Y;
			shadow.M13 = num2 * lightDirection.Z;
			shadow.M23 = num3 * lightDirection.Z;
			shadow.M33 = num4 * lightDirection.Z + num1;
			shadow.M43 = num5 * lightDirection.Z;
			shadow.M14 = 0.0f;
			shadow.M24 = 0.0f;
			shadow.M34 = 0.0f;
			shadow.M44 = num1;
			return shadow;
		}

		[[nodiscard]] static constexpr Matrix CreateReflection(Plane value) noexcept {
			value.Normalize();
			const auto x = value.Normal.X;
			const auto y = value.Normal.Y;
			const auto z = value.Normal.Z;
			const auto num1 = -2.0f * x;
			const auto num2 = -2.0f * y;
			const auto num3 = -2.0f * z;
			Matrix reflection;
			reflection.M11 = (num1 * x + 1.0f);
			reflection.M12 = num2 * x;
			reflection.M13 = num3 * x;
			reflection.M14 = 0.0f;
			reflection.M21 = num1 * y;
			reflection.M22 = (num2 * y + 1.0f);
			reflection.M23 = num3 * y;
			reflection.M24 = 0.0f;
			reflection.M31 = num1 * z;
			reflection.M32 = num2 * z;
			reflection.M33 = (num3 * z + 1.0f);
			reflection.M34 = 0.0f;
			reflection.M41 = num1 * value.D;
			reflection.M42 = num2 * value.D;
			reflection.M43 = num3 * value.D;
			reflection.M44 = 1.0f;
			return reflection;
		}

		//Checks whether a Plane intersects a bounding volume.
		[[nodiscard]] constexpr PlaneIntersectionType Intersects(BoundingBox const& box) const noexcept;
		//Checks whether a Plane intersects a bounding volume.
		[[nodiscard]] constexpr PlaneIntersectionType Intersects(BoundingFrustum const& frustum) const noexcept;
		//Checks whether a Plane intersects a bounding volume.
		[[nodiscard]] constexpr PlaneIntersectionType Intersects(BoundingSphere const& sphere) const noexcept;
		//Checks whether a Plane intersects a bounding volume.
		[[nodiscard]] constexpr std::optional<float> Intersects(Ray const& ray) const noexcept;

		[[nodiscard]] constexpr bool operator==(const Plane& other) const noexcept = default;
	};

	//////////////////////////////////////////////////////////////////
	// BOUNDING FRUSTUM												//
	//////////////////////////////////////////////////////////////////

	//Defines a frustum and helps determine whether forms intersect with it. 
	struct BoundingFrustum final {
		struct InternalRay final {
			Vector3 Position{};
			Vector3 Direction{};
		};

		//Specifies the total number of corners (8) in the BoundingFrustum.
		static constexpr int CornerCount = 8;

		//Creates a new instance of BoundingFrustum.
		constexpr BoundingFrustum() noexcept = default;
		//Creates a new instance of BoundingFrustum.
		constexpr BoundingFrustum(Xna::Matrix const& matrix) noexcept {
			Matrix(matrix);
		}

		//Gets the near plane of the BoundingFrustum.
		[[nodiscard]] constexpr Plane Near() const noexcept { return planes[0]; }
		//Gets the far plane of the BoundingFrustum.
		[[nodiscard]] constexpr Plane Far() const noexcept { return planes[1]; }
		//Gets the left plane of the BoundingFrustum.
		[[nodiscard]] constexpr Plane Left() const noexcept { return planes[2]; }
		//Gets the right plane of the BoundingFrustum.
		[[nodiscard]] constexpr Plane Right() const noexcept { return planes[3]; }
		//Gets the top plane of the BoundingFrustum.
		[[nodiscard]] constexpr Plane Top() const noexcept { return planes[4]; }
		//Gets the bottom plane of the BoundingFrustum.
		[[nodiscard]] constexpr Plane Bottom() const noexcept { return planes[5]; }

		//Gets an array of points that make up the corners of the BoundingFrustum.
		constexpr void GetCorners(std::span<Vector3, CornerCount> destination) const noexcept {
			for (size_t i = 0; i < CornerCount; ++i)
				destination[i] = corners[i];
		}

		//Gets or sets the Matrix that describes this bounding frustum.
		[[nodiscard]] constexpr const Xna::Matrix& Matrix() const noexcept { return matrix; }

		//Gets or sets the Matrix that describes this bounding frustum.
		constexpr void Matrix(Xna::Matrix const& value) noexcept {
			matrix = value;
			planes[2].Normal.X = -value.M14 - value.M11;
			planes[2].Normal.Y = -value.M24 - value.M21;
			planes[2].Normal.Z = -value.M34 - value.M31;
			planes[2].D = -value.M44 - value.M41;
			planes[3].Normal.X = -value.M14 + value.M11;
			planes[3].Normal.Y = -value.M24 + value.M21;
			planes[3].Normal.Z = -value.M34 + value.M31;
			planes[3].D = -value.M44 + value.M41;
			planes[4].Normal.X = -value.M14 + value.M12;
			planes[4].Normal.Y = -value.M24 + value.M22;
			planes[4].Normal.Z = -value.M34 + value.M32;
			planes[4].D = -value.M44 + value.M42;
			planes[5].Normal.X = -value.M14 - value.M12;
			planes[5].Normal.Y = -value.M24 - value.M22;
			planes[5].Normal.Z = -value.M34 - value.M32;
			planes[5].D = -value.M44 - value.M42;
			planes[0].Normal.X = -value.M13;
			planes[0].Normal.Y = -value.M23;
			planes[0].Normal.Z = -value.M33;
			planes[0].D = -value.M43;
			planes[1].Normal.X = -value.M14 + value.M13;
			planes[1].Normal.Y = -value.M24 + value.M23;
			planes[1].Normal.Z = -value.M34 + value.M33;
			planes[1].D = -value.M44 + value.M43;

			for (size_t index = 0; index < PlaneCount; ++index)
			{
				const auto lengthSq = planes[index].Normal.LengthSquared();
				if (lengthSq <= std::numeric_limits<float>::epsilon()) {
					planes[index] = Plane{};
					continue;
				}

				const auto num = MathHelper::Sqrt(lengthSq);
				planes[index].Normal = planes[index].Normal / num;
				planes[index].D /= num;
			}

			auto intersectionLine1 = BoundingFrustum::ComputeIntersectionLine(planes[0], planes[2]);
			corners[0] = BoundingFrustum::ComputeIntersection(planes[4], intersectionLine1);
			corners[3] = BoundingFrustum::ComputeIntersection(planes[5], intersectionLine1);
			auto intersectionLine2 = BoundingFrustum::ComputeIntersectionLine(planes[3], planes[0]);
			corners[1] = BoundingFrustum::ComputeIntersection(planes[4], intersectionLine2);
			corners[2] = BoundingFrustum::ComputeIntersection(planes[5], intersectionLine2);
			intersectionLine2 = BoundingFrustum::ComputeIntersectionLine(planes[2], planes[1]);
			corners[4] = BoundingFrustum::ComputeIntersection(planes[4], intersectionLine2);
			corners[7] = BoundingFrustum::ComputeIntersection(planes[5], intersectionLine2);
			intersectionLine2 = BoundingFrustum::ComputeIntersectionLine(planes[1], planes[3]);
			corners[5] = BoundingFrustum::ComputeIntersection(planes[4], intersectionLine2);
			corners[6] = BoundingFrustum::ComputeIntersection(planes[5], intersectionLine2);
		}

		[[nodiscard]] constexpr PlaneIntersectionType Intersects(Plane plane) const noexcept {
			int num = 0;
			for (size_t index = 0; index < CornerCount; ++index)
			{
				auto result = Vector3::Dot(corners[index], plane.Normal);

				if (result + plane.D > 0.0f)
					num |= 1;
				else
					num |= 2;

				if (num == 3)
					return PlaneIntersectionType::Intersecting;
			}
			return num != 1 ? PlaneIntersectionType::Back : PlaneIntersectionType::Front;
		}

		[[nodiscard]] constexpr bool Intersects(BoundingFrustum const& frustum) const noexcept {
			return Contains(frustum) != ContainmentType::Disjoint;
		}

		[[nodiscard]] constexpr ContainmentType Contains(BoundingFrustum const& frustum) const noexcept {
			if (*this == frustum)
				return ContainmentType::Contains;

			auto intersects = false;
			for (size_t i = 0; i < PlaneCount; ++i)
			{
				PlaneIntersectionType planeIntersectionType = frustum.Intersects(planes[i]);
				switch (planeIntersectionType)
				{
				case PlaneIntersectionType::Front:
					return ContainmentType::Disjoint;
				case PlaneIntersectionType::Intersecting:
					intersects = true;
					break;
				}
			}
			return intersects ? ContainmentType::Intersects : ContainmentType::Contains;
		}

		[[nodiscard]] constexpr ContainmentType Contains(Vector3 point) const noexcept {
			for (size_t i = 0; i < PlaneCount; ++i) {
				const auto& plane = planes[i];

				if (plane.DotCoordinate(point) > 1e-5f)
					return ContainmentType::Disjoint;
			}

			return ContainmentType::Contains;
		}

		[[nodiscard]] constexpr ContainmentType Contains(BoundingSphere box) const noexcept;
		[[nodiscard]] constexpr ContainmentType Contains(BoundingBox const& box) const noexcept;
		[[nodiscard]] constexpr std::optional<float> Intersects(Ray const& ray) const noexcept;
		[[nodiscard]] constexpr bool Intersects(BoundingBox const& box) const noexcept;
		[[nodiscard]] constexpr bool Intersects(BoundingSphere box) const noexcept;

		[[nodiscard]] constexpr bool operator==(BoundingFrustum const& other) const noexcept = default;

		[[nodiscard]] constexpr Vector3 operator[](size_t index) const noexcept {
			if (index < 0)
				index = 0;
			else if (index >= CornerCount)
				index = CornerCount - 1;

			return corners[static_cast<size_t>(index)];
		}

	private:
		static constexpr InternalRay ComputeIntersectionLine(Plane p1, Plane p2) noexcept {
			InternalRay intersectionLine{};
			intersectionLine.Direction = Vector3::Cross(p1.Normal, p2.Normal);
			const auto num = intersectionLine.Direction.LengthSquared();

			if (num <= std::numeric_limits<float>::epsilon())
				return intersectionLine; // Returns zero ray if the planes are parallel

			intersectionLine.Position = Vector3::Cross(-p1.D * p2.Normal + p2.D * p1.Normal, intersectionLine.Direction) / num;
			return intersectionLine;
		}

		static constexpr Vector3 ComputeIntersection(Plane plane, InternalRay const& ray) noexcept {
			const auto denom = Vector3::Dot(plane.Normal, ray.Direction);
			if (MathHelper::Abs(denom) <= std::numeric_limits<float>::epsilon())
				return ray.Position; // Avoids division by zero if the ray is parallel to the plane

			const auto num = (-plane.D - Vector3::Dot(plane.Normal, ray.Position)) / denom;
			return ray.Position + ray.Direction * num;
		}

	private:
		Vector3 corners[8]{};
		Plane planes[6]{};
		Xna::Matrix matrix{ Xna::Matrix::Identity() };
		static constexpr int PlaneCount = 6;

		friend struct BoundingSphere;
	};

	//////////////////////////////////////////////////////////////////
	// BOUNDING BOX													//
	//////////////////////////////////////////////////////////////////

	//Defines an axis-aligned box-shaped 3D volume. 
	struct BoundingBox final {
		//Specifies the total number of corners (8) in the BoundingBox.
		static constexpr int CornerCount = 8;

		//The minimum point the BoundingBox contains.
		Vector3 Min{};
		//The maximum point the BoundingBox contains.		 
		Vector3 Max{};

		//Creates a new instance of BoundingBox.
		constexpr BoundingBox() noexcept = default;
		//Creates a new instance of BoundingBox.
		constexpr BoundingBox(Vector3 min, Vector3 max) noexcept : Min(min), Max(max) {}

		[[nodiscard]] constexpr bool operator==(BoundingBox const& other) const noexcept = default;

		//Gets an array of points that make up the corners of the BoundingBox.
		constexpr void GetCorners(std::span<Vector3, CornerCount> corners) const noexcept {
			corners[0].X = Min.X;
			corners[0].Y = Max.Y;
			corners[0].Z = Max.Z;
			corners[1].X = Max.X;
			corners[1].Y = Max.Y;
			corners[1].Z = Max.Z;
			corners[2].X = Max.X;
			corners[2].Y = Min.Y;
			corners[2].Z = Max.Z;
			corners[3].X = Min.X;
			corners[3].Y = Min.Y;
			corners[3].Z = Max.Z;
			corners[4].X = Min.X;
			corners[4].Y = Max.Y;
			corners[4].Z = Min.Z;
			corners[5].X = Max.X;
			corners[5].Y = Max.Y;
			corners[5].Z = Min.Z;
			corners[6].X = Max.X;
			corners[6].Y = Min.Y;
			corners[6].Z = Min.Z;
			corners[7].X = Min.X;
			corners[7].Y = Min.Y;
			corners[7].Z = Min.Z;
		}

		//Creates the smallest BoundingBox that contains the two specified BoundingBox instances. 
		[[nodiscard]] static constexpr BoundingBox CreateMerged(BoundingBox const& original, BoundingBox const& additional) noexcept {
			BoundingBox merged;
			merged.Min = Vector3::Min(original.Min, additional.Min);
			merged.Max = Vector3::Max(original.Max, additional.Max);
			return merged;
		}

		//Creates the smallest BoundingBox that will contain a group of points.
		[[nodiscard]] static constexpr BoundingBox CreateFromPoints(std::span<const Vector3> points) noexcept {
			if (points.empty())
				return {};

			constexpr float floatLowestVal = std::numeric_limits<float>::lowest();
			constexpr float floatMaxVal = std::numeric_limits<float>::max();

			Vector3 result1 = Vector3(floatMaxVal);
			Vector3 result2 = Vector3(floatLowestVal);

			for (size_t i = 0; i < points.size(); ++i) {
				const auto& point = points[i];
				result1 = Vector3::Min(result1, point);
				result2 = Vector3::Max(result2, point);
			}

			return BoundingBox(result1, result2);
		}

		//Checks whether the current BoundingBox intersects with another bounding volume.
		[[nodiscard]] constexpr bool Intersects(BoundingBox const& box) const noexcept {
			return Max.X >= box.Min.X
				&& Min.X <= box.Max.X
				&& Max.Y >= box.Min.Y
				&& Min.Y <= box.Max.Y
				&& Max.Z >= box.Min.Z
				&& Min.Z <= box.Max.Z;
		}

		//Checks whether the current BoundingBox intersects with another bounding volume.
		[[nodiscard]] constexpr bool Intersects(BoundingFrustum const& frustum) const noexcept {
			return frustum.Intersects(*this);
		}

		//Checks whether the current BoundingBox intersects with another bounding volume.
		[[nodiscard]] constexpr PlaneIntersectionType Intersects(Plane plane) const noexcept {
			return plane.Intersects(*this);
		}

		//Tests whether the BoundingBox overlaps another bounding volume.
		[[nodiscard]] constexpr ContainmentType Contains(BoundingBox const& box) const noexcept {
			if (Max.X < box.Min.X || Min.X > box.Max.X || Max.Y < box.Min.Y || Min.Y > box.Max.Y || Max.Z < box.Min.Z || Min.Z > box.Max.Z)
				return ContainmentType::Disjoint;
			return Min.X > box.Min.X || box.Max.X > Max.X || Min.Y > box.Min.Y || box.Max.Y > Max.Y || Min.Z > box.Min.Z || box.Max.Z > Max.Z
				? ContainmentType::Intersects
				: ContainmentType::Contains;
		}

		//Tests whether the BoundingBox overlaps another bounding volume.
		[[nodiscard]] constexpr ContainmentType Contains(BoundingFrustum const& frustum) const noexcept {
			if (!frustum.Intersects(*this))
				return ContainmentType::Disjoint;

			for (size_t i = 0; i < frustum.CornerCount; ++i) {
				const auto corner = frustum[i];

				if (Contains(corner) == ContainmentType::Disjoint)
					return ContainmentType::Intersects;
			}
			return ContainmentType::Contains;
		}

		//Tests whether the BoundingBox overlaps another bounding volume.
		[[nodiscard]] constexpr ContainmentType Contains(Vector3 point) const noexcept {
			return Min.X > point.X || point.X > Max.X || Min.Y > point.Y || point.Y > Max.Y || Min.Z > point.Z || point.Z > Max.Z
				? ContainmentType::Disjoint
				: ContainmentType::Contains;
		}

		//Creates the smallest BoundingBox that will contain the specified BoundingSphere. 
		[[nodiscard]] static constexpr BoundingBox CreateFromSphere(BoundingSphere sphere) noexcept;

		//Checks whether the current BoundingBox intersects with another bounding volume.
		[[nodiscard]] constexpr std::optional<float> Intersects(Ray const& ray) const noexcept;
		//Checks whether the current BoundingBox intersects with another bounding volume.
		[[nodiscard]] constexpr bool Intersects(BoundingSphere const& sphere) const noexcept;

		//Tests whether the BoundingBox overlaps another bounding volume.
		[[nodiscard]] constexpr ContainmentType Contains(BoundingSphere const& sphere) const noexcept;
	};

	//////////////////////////////////////////////////////////////////
	// BOUNDING SPHERE												//
	//////////////////////////////////////////////////////////////////

	//Defines a sphere. 
	struct BoundingSphere final {
		//The center point of the sphere.
		Vector3 Center{};
		//The radius of the sphere.
		float Radius{ 0 };

		//Creates a new instance of BoundingSphere.
		constexpr BoundingSphere() noexcept = default;
		//Creates a new instance of BoundingSphere.
		constexpr BoundingSphere(Vector3 center, float radius) noexcept : Center(center), Radius(radius < 0.0f ? 0.0f : radius) {}

		[[nodiscard]] constexpr bool operator==(BoundingSphere const& other) const noexcept = default;

		//Creates a BoundingSphere that contains the two specified BoundingSphere instances. 
		[[nodiscard]] static constexpr BoundingSphere CreateMerged(BoundingSphere const& original, BoundingSphere const& additional) noexcept {
			Vector3 result = Vector3::Subtract(additional.Center, original.Center);
			float num1 = result.Length();
			float radius1 = original.Radius;
			float radius2 = additional.Radius;

			if (radius1 + radius2 >= num1) {
				if (radius1 - radius2 >= num1)
					return original;
				if (radius2 - radius1 >= num1)
					return additional;
			}

			if (num1 <= std::numeric_limits<float>::epsilon())
				return radius1 >= radius2 ? original : additional;

			Vector3 vector3 = result * (1.0f / num1);
			const auto num2 = MathHelper::Min(-radius1, num1 - radius2);
			const auto num3 = (MathHelper::Max(radius1, num1 + radius2) - num2) * 0.5F;
			BoundingSphere merged;
			merged.Center = original.Center + vector3 * (num3 + num2);
			merged.Radius = num3;
			return merged;
		}

		//Creates the smallest BoundingSphere that can contain a specified BoundingBox. 
		[[nodiscard]] static constexpr BoundingSphere CreateFromBoundingBox(BoundingBox const& box) noexcept {
			BoundingSphere fromBoundingBox;
			fromBoundingBox.Center = Vector3::Lerp(box.Min, box.Max, 0.5f);
			const auto result = Vector3::Distance(box.Min, box.Max);
			fromBoundingBox.Radius = result * 0.5f;
			return fromBoundingBox;
		}

		//Creates a BoundingSphere that can contain a specified list of points.
		[[nodiscard]] static constexpr BoundingSphere CreateFromPoints(std::span<const Vector3> points) noexcept {
			if (points.empty())
				return {};

			Vector3 current;
			auto vector3_1 = current = points[0];
			auto vector3_2 = current;
			auto vector3_3 = current;
			auto vector3_4 = current;
			auto vector3_5 = current;
			auto vector3_6 = current;

			for (size_t i = 0; i < points.size(); ++i) {
				const auto& point = points[i];

				if (point.X < vector3_6.X)
					vector3_6 = point;
				if (point.X > vector3_5.X)
					vector3_5 = point;
				if (point.Y < vector3_4.Y)
					vector3_4 = point;
				if (point.Y > vector3_3.Y)
					vector3_3 = point;
				if (point.Z < vector3_2.Z)
					vector3_2 = point;
				if (point.Z > vector3_1.Z)
					vector3_1 = point;
			}

			auto result1 = Vector3::Distance(vector3_5, vector3_6);
			auto result2 = Vector3::Distance(vector3_3, vector3_4);
			auto result3 = Vector3::Distance(vector3_1, vector3_2);
			Vector3 result4;
			float num1 = 0;

			if (result1 > result2)
			{
				if (result1 > result3)
				{
					result4 = Vector3::Lerp(vector3_5, vector3_6, 0.5f);
					num1 = result1 * 0.5f;
				}
				else
				{
					result4 = Vector3::Lerp(vector3_1, vector3_2, 0.5f);
					num1 = result3 * 0.5f;
				}
			}
			else if (result2 > result3)
			{
				result4 = Vector3::Lerp(vector3_3, vector3_4, 0.5f);
				num1 = result2 * 0.5f;
			}
			else
			{
				result4 = Vector3::Lerp(vector3_1, vector3_2, 0.5f);
				num1 = result3 * 0.5f;
			}

			for (size_t i = 0; i < points.size(); ++i) {
				const auto& point = points[i];

				Vector3 vector3_7;
				vector3_7.X = point.X - result4.X;
				vector3_7.Y = point.Y - result4.Y;
				vector3_7.Z = point.Z - result4.Z;
				float num2 = vector3_7.Length();

				if (num2 > num1) {
					num1 = (num1 + num2) * 0.5F;
					result4 += (1.0F - num1 / num2) * vector3_7;
				}
			}

			BoundingSphere fromPoints;
			fromPoints.Center = result4;
			fromPoints.Radius = num1;
			return fromPoints;
		}

		//Creates the smallest BoundingSphere that can contain a specified BoundingFrustum. 
		[[nodiscard]] static constexpr BoundingSphere CreateFromFrustum(BoundingFrustum const& frustum) noexcept {
			return BoundingSphere::CreateFromPoints(frustum.corners);
		}

		//Checks whether the current BoundingSphere intersects another bounding volume.
		[[nodiscard]] constexpr bool Intersects(BoundingBox const& box) const noexcept {
			Vector3 result1 = Vector3::Clamp(Center, box.Min, box.Max);
			float result2 = Vector3::DistanceSquared(Center, result1);
			return result2 <= Radius * Radius;
		}

		//Checks whether the current BoundingSphere intersects another bounding volume.
		[[nodiscard]] constexpr bool Intersects(BoundingFrustum const& frustum) const noexcept {
			return frustum.Intersects(*this);
		}

		//Checks whether the current BoundingSphere intersects another bounding volume.
		[[nodiscard]] constexpr PlaneIntersectionType Intersects(Plane plane) const noexcept {
			const auto num = (Center.X * plane.Normal.X + Center.Y * plane.Normal.Y + Center.Z * plane.Normal.Z) + plane.D;

			if (num > Radius)
				return PlaneIntersectionType::Front;

			return num < -Radius ? PlaneIntersectionType::Back : PlaneIntersectionType::Intersecting;
		}

		//Checks whether the current BoundingSphere intersects another bounding volume.
		[[nodiscard]] constexpr bool Intersects(BoundingSphere const& sphere) const noexcept {
			const auto result = Vector3::DistanceSquared(Center, sphere.Center);
			const auto radius1 = Radius;
			const auto radius2 = sphere.Radius;
			return radius1 * radius1 + 2.0F * radius1 * radius2 + radius2 * radius2 > result;
		}

		//Checks whether the current BoundingSphere contains a specified bounding volume.
		[[nodiscard]] constexpr ContainmentType Contains(BoundingBox const& box) const noexcept {
			if (!box.Intersects(*this))
				return ContainmentType::Disjoint;
			float num = Radius * Radius;
			Vector3 vector3;
			vector3.X = Center.X - box.Min.X;
			vector3.Y = Center.Y - box.Max.Y;
			vector3.Z = Center.Z - box.Max.Z;
			if (vector3.LengthSquared() > num)
				return ContainmentType::Intersects;
			vector3.X = Center.X - box.Max.X;
			vector3.Y = Center.Y - box.Max.Y;
			vector3.Z = Center.Z - box.Max.Z;
			if (vector3.LengthSquared() > num)
				return ContainmentType::Intersects;
			vector3.X = Center.X - box.Max.X;
			vector3.Y = Center.Y - box.Min.Y;
			vector3.Z = Center.Z - box.Max.Z;
			if (vector3.LengthSquared() > num)
				return ContainmentType::Intersects;
			vector3.X = Center.X - box.Min.X;
			vector3.Y = Center.Y - box.Min.Y;
			vector3.Z = Center.Z - box.Max.Z;
			if (vector3.LengthSquared() > num)
				return ContainmentType::Intersects;
			vector3.X = Center.X - box.Min.X;
			vector3.Y = Center.Y - box.Max.Y;
			vector3.Z = Center.Z - box.Min.Z;
			if (vector3.LengthSquared() > num)
				return ContainmentType::Intersects;
			vector3.X = Center.X - box.Max.X;
			vector3.Y = Center.Y - box.Max.Y;
			vector3.Z = Center.Z - box.Min.Z;
			if (vector3.LengthSquared() > num)
				return ContainmentType::Intersects;
			vector3.X = Center.X - box.Max.X;
			vector3.Y = Center.Y - box.Min.Y;
			vector3.Z = Center.Z - box.Min.Z;
			if (vector3.LengthSquared() > num)
				return ContainmentType::Intersects;
			vector3.X = Center.X - box.Min.X;
			vector3.Y = Center.Y - box.Min.Y;
			vector3.Z = Center.Z - box.Min.Z;
			return vector3.LengthSquared() > num
				? ContainmentType::Intersects
				: ContainmentType::Contains;
		}

		//Checks whether the current BoundingSphere contains a specified bounding volume.
		[[nodiscard]] constexpr ContainmentType Contains(BoundingFrustum const& frustum) const noexcept {
			if (!frustum.Intersects(*this))
				return ContainmentType::Disjoint;

			float num = Radius * Radius;
			for (size_t i = 0; i < BoundingFrustum::CornerCount; ++i)
			{
				const auto corner = frustum[i];

				Vector3 vector3;
				vector3.X = corner.X - Center.X;
				vector3.Y = corner.Y - Center.Y;
				vector3.Z = corner.Z - Center.Z;

				if (vector3.LengthSquared() > num)
					return ContainmentType::Intersects;
			}

			return ContainmentType::Contains;
		}

		//Checks whether the current BoundingSphere contains a specified bounding volume.
		[[nodiscard]] constexpr ContainmentType Contains(Vector3 point) const noexcept {
			return Vector3::DistanceSquared(point, Center) >= Radius * Radius
				? ContainmentType::Disjoint
				: ContainmentType::Contains;
		}

		//Checks whether the current BoundingSphere contains a specified bounding volume.
		[[nodiscard]] constexpr ContainmentType Contains(BoundingSphere const& sphere) const noexcept {
			const auto result = Vector3::Distance(Center, sphere.Center);
			const auto radius1 = Radius;
			const auto radius2 = sphere.Radius;
			if (radius1 + radius2 < result)
				return ContainmentType::Disjoint;
			return radius1 - radius2 < result
				? ContainmentType::Intersects
				: ContainmentType::Contains;
		}

		//Translates and scales the BoundingSphere using a given Matrix.
		[[nodiscard]] constexpr BoundingSphere Transform(Matrix const& matrix) const noexcept {
			BoundingSphere boundingSphere;
			boundingSphere.Center = Vector3::Transform(Center, matrix);
			float d = MathHelper::Max((matrix.M11 * matrix.M11 + matrix.M12 * matrix.M12 + matrix.M13 * matrix.M13), MathHelper::Max((matrix.M21 * matrix.M21 + matrix.M22 * matrix.M22 + matrix.M23 * matrix.M23), (matrix.M31 * matrix.M31 + matrix.M32 * matrix.M32 + matrix.M33 * matrix.M33)));
			boundingSphere.Radius = Radius * MathHelper::Sqrt(d);
			return boundingSphere;
		}

		//Checks whether the current BoundingSphere intersects another bounding volume.
		[[nodiscard]] constexpr std::optional<float> Intersects(Ray const& ray) const noexcept;
	};

	//////////////////////////////////////////////////////////////////
	// RAY															//
	//////////////////////////////////////////////////////////////////

	struct Ray final {
		//Specifies the starting point of the Ray.
		Vector3 Position{};
		//Unit vector specifying the direction the Ray is pointing.
		Vector3 Direction{};

		//Creates a new instance of Ray.
		constexpr Ray() noexcept = default;

		//Creates a new instance of Ray.
		constexpr Ray(Vector3 position, Vector3 direction) noexcept : Position(position), Direction(direction) {}

		constexpr bool operator==(Ray const& other) const noexcept = default;

		//Checks whether the Ray intersects a specified plane or bounding volume. 
		[[nodiscard]] constexpr std::optional<float> Intersects(BoundingBox const& box) const noexcept {
			return box.Intersects(*this);
		}

		//Checks whether the Ray intersects a specified plane or bounding volume. 
		[[nodiscard]] constexpr std::optional<float> Intersects(BoundingFrustum const& frustum) const noexcept {
			return frustum.Intersects(*this);
		}

		//Checks whether the Ray intersects a specified plane or bounding volume. 
		[[nodiscard]] constexpr std::optional<float> Intersects(Plane plane) const noexcept {
			return plane.Intersects(*this);
		}

		//Checks whether the Ray intersects a specified plane or bounding volume. 
		[[nodiscard]] constexpr std::optional<float> Intersects(BoundingSphere const& sphere) const noexcept {
			return sphere.Intersects(*this);
		}
	};

	//////////////////////////////////////////////////////////////////
	// IMPLS														//
	//////////////////////////////////////////////////////////////////

	constexpr PlaneIntersectionType Plane::Intersects(BoundingFrustum const& frustum) const noexcept {
		return frustum.Intersects(*this);
	}

	constexpr PlaneIntersectionType Plane::Intersects(BoundingBox const& box) const noexcept {
		Vector3 vector3_1;
		vector3_1.X = Normal.X >= 0.0f ? box.Min.X : box.Max.X;
		vector3_1.Y = Normal.Y >= 0.0f ? box.Min.Y : box.Max.Y;
		vector3_1.Z = Normal.Z >= 0.0f ? box.Min.Z : box.Max.Z;
		Vector3 vector3_2;
		vector3_2.X = Normal.X >= 0.0f ? box.Max.X : box.Min.X;
		vector3_2.Y = Normal.Y >= 0.0f ? box.Max.Y : box.Min.Y;
		vector3_2.Z = Normal.Z >= 0.0f ? box.Max.Z : box.Min.Z;

		if (Normal.X * vector3_1.X + Normal.Y * vector3_1.Y + Normal.Z * vector3_1.Z + D > 0.0f)
			return PlaneIntersectionType::Front;

		return Normal.X * vector3_2.X + Normal.Y * vector3_2.Y + Normal.Z * vector3_2.Z + D < 0.0f
			? PlaneIntersectionType::Back : PlaneIntersectionType::Intersecting;
	}

	constexpr bool BoundingFrustum::Intersects(BoundingBox const& box) const noexcept {
		const auto containment = Contains(box);
		return containment != ContainmentType::Disjoint;
	}

	constexpr ContainmentType BoundingFrustum::Contains(BoundingBox const& box) const noexcept {
		bool flag = false;
		for (size_t i = 0; i < PlaneCount; ++i)
		{
			const auto& plane = planes[i];

			switch (box.Intersects(plane))
			{
			case PlaneIntersectionType::Front:
				return ContainmentType::Disjoint;
			case PlaneIntersectionType::Intersecting:
				flag = true;
				break;
			}
		}
		return !flag ? ContainmentType::Contains : ContainmentType::Intersects;
	}

	constexpr PlaneIntersectionType Plane::Intersects(BoundingSphere const& sphere) const noexcept {
		const auto num = (sphere.Center.X * Normal.X + sphere.Center.Y * Normal.Y + sphere.Center.Z * Normal.Z) + D;

		if (num > sphere.Radius)
			return PlaneIntersectionType::Front;

		return num < -sphere.Radius
			? PlaneIntersectionType::Back : PlaneIntersectionType::Intersecting;
	}

	constexpr ContainmentType BoundingFrustum::Contains(BoundingSphere sphere) const noexcept {
		auto center = sphere.Center;
		auto radius = sphere.Radius;
		auto num1 = 0;
		for (size_t i = 0; i < PlaneCount; ++i)
		{
			const auto& plane = planes[i];

			auto num2 = (plane.Normal.X * center.X + plane.Normal.Y * center.Y + plane.Normal.Z * center.Z) + plane.D;

			if (num2 > radius)
				return ContainmentType::Disjoint;

			if (num2 < -radius)
				++num1;
		}

		return num1 != 6 ? ContainmentType::Intersects : ContainmentType::Contains;
	}

	constexpr bool BoundingFrustum::Intersects(BoundingSphere sphere) const noexcept {
		const auto containment = Contains(sphere);
		return containment != ContainmentType::Disjoint;
	}

	constexpr BoundingBox BoundingBox::CreateFromSphere(BoundingSphere sphere) noexcept {
		BoundingBox fromSphere;
		fromSphere.Min.X = sphere.Center.X - sphere.Radius;
		fromSphere.Min.Y = sphere.Center.Y - sphere.Radius;
		fromSphere.Min.Z = sphere.Center.Z - sphere.Radius;
		fromSphere.Max.X = sphere.Center.X + sphere.Radius;
		fromSphere.Max.Y = sphere.Center.Y + sphere.Radius;
		fromSphere.Max.Z = sphere.Center.Z + sphere.Radius;
		return fromSphere;
	}

	constexpr bool BoundingBox::Intersects(BoundingSphere const& sphere) const noexcept {
		const auto result1 = Vector3::Clamp(sphere.Center, Min, Max);
		const auto result2 = Vector3::DistanceSquared(sphere.Center, result1);
		return result2 <= sphere.Radius * sphere.Radius;
	}

	constexpr ContainmentType BoundingBox::Contains(BoundingSphere const& sphere) const noexcept {
		Vector3 result1 = Vector3::Clamp(sphere.Center, Min, Max);
		float result2 = Vector3::DistanceSquared(sphere.Center, result1);
		float radius = sphere.Radius;

		if (result2 > radius * radius)
			return ContainmentType::Disjoint;

		return Min.X + radius > sphere.Center.X
			|| sphere.Center.X > Max.X - radius
			|| Max.X - Min.X <= radius
			|| Min.Y + radius > sphere.Center.Y
			|| sphere.Center.Y > Max.Y - radius
			|| Max.Y - Min.Y <= radius
			|| Min.Z + radius > sphere.Center.Z
			|| sphere.Center.Z > Max.Z - radius
			|| Max.Z - Min.Z <= radius
			? ContainmentType::Intersects
			: ContainmentType::Contains;
	}

	constexpr std::optional<float> BoundingFrustum::Intersects(Ray const& ray) const noexcept {
		float tMin = 0.0f;
		float tMax = std::numeric_limits<float>::max();

		for (size_t i = 0; i < PlaneCount; ++i) {
			const auto& plane = planes[i];
			const float denom = Vector3::Dot(plane.Normal, ray.Direction);
			const float dist = plane.DotCoordinate(ray.Position);

			if (MathHelper::Abs(denom) <= std::numeric_limits<float>::epsilon()) {
				// Ray parallel to the plane: if it lies in the positive half-space (outside), there is no intersection.
				if (dist > 0.0f)
					return {};
			}
			else {
				const float t = -dist / denom;
				if (denom < 0.0f) {
					// Ray entering the internal half-space of the plane (normals point outward)
					tMin = MathHelper::Max(tMin, t);
				}
				else {
					// Ray leaving the internal half-space of the plane
					tMax = MathHelper::Min(tMax, t);
				}

				if (tMin > tMax)
					return {};
			}
		}

		return tMin;
	}

	constexpr std::optional<float> BoundingSphere::Intersects(Ray const& ray) const noexcept {
		const auto num1 = Center.X - ray.Position.X;
		const auto num2 = Center.Y - ray.Position.Y;
		const auto num3 = Center.Z - ray.Position.Z;
		const auto num4 = (num1 * num1 + num2 * num2 + num3 * num3);
		const auto num5 = Radius * Radius;

		if (num4 <= num5)
			return 0.0f;

		const auto num6 = (num1 * ray.Direction.X + num2 * ray.Direction.Y + num3 * ray.Direction.Z);

		if (num6 < 0.0f)
			return {};

		const auto num7 = num4 - num6 * num6;

		if (num7 > num5)
			return {};

		const auto num8 = MathHelper::Sqrt(num5 - num7);

		return num6 - num8;
	}

	constexpr std::optional<float> BoundingBox::Intersects(Ray const& ray) const noexcept {
		float num1 = 0.0f;
		float num2 = std::numeric_limits<float>::max();

		if (MathHelper::Abs(ray.Direction.X) < std::numeric_limits<float>::epsilon())
		{
			if (ray.Position.X < Min.X || ray.Position.X > Max.X)
				return {};
		}
		else
		{
			const auto num3 = 1.0f / ray.Direction.X;
			auto num4 = (Min.X - ray.Position.X) * num3;
			auto num5 = (Max.X - ray.Position.X) * num3;
			if (num4 > num5)
			{
				float num6 = num4;
				num4 = num5;
				num5 = num6;
			}
			num1 = MathHelper::Max(num4, num1);
			num2 = MathHelper::Min(num5, num2);
			if (num1 > num2)
				return {};
		}
		if (MathHelper::Abs(ray.Direction.Y) < std::numeric_limits<float>::epsilon())
		{
			if (ray.Position.Y < Min.Y || ray.Position.Y > Max.Y)
				return {};
		}
		else
		{
			const auto num7 = 1.0f / ray.Direction.Y;
			auto num8 = (Min.Y - ray.Position.Y) * num7;
			auto num9 = (Max.Y - ray.Position.Y) * num7;
			if (num8 > num9)
			{
				float num10 = num8;
				num8 = num9;
				num9 = num10;
			}
			num1 = MathHelper::Max(num8, num1);
			num2 = MathHelper::Min(num9, num2);
			if (num1 > num2)
				return {};
		}
		if (MathHelper::Abs(ray.Direction.Z) < std::numeric_limits<float>::epsilon())
		{
			if (ray.Position.Z < Min.Z || ray.Position.Z > Max.Z)
				return {};
		}
		else
		{
			const auto num11 = 1.0f / ray.Direction.Z;
			auto num12 = (Min.Z - ray.Position.Z) * num11;
			auto num13 = (Max.Z - ray.Position.Z) * num11;
			if (num12 > num13)
			{
				float num14 = num12;
				num12 = num13;
				num13 = num14;
			}
			num1 = MathHelper::Max(num12, num1);
			const auto num15 = MathHelper::Min(num13, num2);
			if (num1 > num15)
				return {};
		}
		return num1;
	}

	//Checks whether a Plane intersects a bounding volume.
	constexpr std::optional<float> Plane::Intersects(Ray const& ray) const noexcept {
		const auto num1 = (Normal.X * ray.Direction.X + Normal.Y * ray.Direction.Y + Normal.Z * ray.Direction.Z);

		if (MathHelper::Abs(num1) < 1e-5f)
			return {};

		const auto num2 = (Normal.X * ray.Position.X + Normal.Y * ray.Position.Y + Normal.Z * ray.Position.Z);
		auto num3 = (-D - num2) / num1;

		if (num3 < 0.0f)
		{
			if (num3 < -1e-5f)
				return {};
			num3 = 0.0f;
		}

		return num3;
	}
}

//////////////////////////////////////////////////////////////////
// COLOR														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	// Represents a four-component color using red, green, blue, and alpha data. 	
	// Para usar Color no bgfx é necessário conversão:
	// uint32_t rgba = (color.R() << 24) | (color.G() << 16) | (color.B() << 8) | color.A();
	// bgfx::setViewClear(viewId, BGFX_CLEAR_COLOR | BGFX_CLEAR_DEPTH, rgba, 1.0f, 0);
	struct Color {
		//Creates a new instance of the class.
		constexpr Color() = default;

		//Creates a new instance of the class.
		constexpr Color(uint32_t packedValue) : _packedValue(packedValue) {}

		//Creates a new instance of the class.
		constexpr Color(int32_t r, int32_t g, int32_t b, int32_t a = 255U) {
			if (((r | g | b | a) & -256) != 0)
			{
				r = ClampToByte32(r);
				g = ClampToByte32(g);
				b = ClampToByte32(b);
				a = ClampToByte32(a);
			}

			g <<= 8;
			b <<= 16;
			a <<= 24;

			_packedValue = static_cast<uint32_t>(r | g | b | a);
		}

		//Creates a new instance of the class.
		constexpr Color(float r, float g, float b, float a = 1.0F)
			: Color(
				static_cast<int32_t>(MathHelper::Clamp(r, 0.0f, 1.0f) * 255.0f),
				static_cast<int32_t>(MathHelper::Clamp(g, 0.0f, 1.0f) * 255.0f),
				static_cast<int32_t>(MathHelper::Clamp(b, 0.0f, 1.0f) * 255.0f),
				static_cast<int32_t>(MathHelper::Clamp(a, 0.0f, 1.0f) * 255.0f)) {}

		//Creates a new instance of the class.
		constexpr Color(Vector3 const& vector)
			: Color(static_cast<int32_t>(MathHelper::Clamp(vector.X, 0.0f, 1.0f) * 255.0f),
				static_cast<int32_t>(MathHelper::Clamp(vector.Y, 0.0f, 1.0f) * 255.0f),
				static_cast<int32_t>(MathHelper::Clamp(vector.Z, 0.0f, 1.0f) * 255.0f)) {}

		//Creates a new instance of the class.
		constexpr Color(Vector4 const& vector)
			: Color(static_cast<int32_t>(MathHelper::Clamp(vector.X, 0.0f, 1.0f) * 255.0f),
				static_cast<int32_t>(MathHelper::Clamp(vector.Y, 0.0f, 1.0f) * 255.0f),
				static_cast<int32_t>(MathHelper::Clamp(vector.Z, 0.0f, 1.0f) * 255.0f),
				static_cast<int32_t>(MathHelper::Clamp(vector.W, 0.0f, 1.0f) * 255.0f)) {}

		//Converts a non-premultipled alpha color to a color that contains premultiplied alpha.
		static constexpr  Color FromNonPremultiplied(Vector4 const& vector) {
			return Color(vector.X * vector.W, vector.Y * vector.W, vector.Z * vector.W, vector.W);
		}

		//Converts a non-premultipled alpha color to a color that contains premultiplied alpha.
		static constexpr Color FromNonPremultiplied(int32_t r, int32_t g, int32_t b, int32_t a) {
			return Color(r * a / 255, g * a / 255, b * a / 255, a);
		}

		//Gets a three-component vector representation for this object.
		constexpr Vector3 ToVector3() const {
			Vector3 vector3;
			const auto byteMax = static_cast<uint32_t>(ByteMaxValue);
			vector3.X = UnpackUNorm(byteMax, _packedValue);
			vector3.Y = UnpackUNorm(byteMax, _packedValue >> 8);
			vector3.Z = UnpackUNorm(byteMax, _packedValue >> 16);
			return vector3;
		}

		//Gets a four-component vector representation for this object.
		constexpr Vector4 ToVector4() const {
			Vector4 vector4;
			const auto byteMax = static_cast<uint32_t>(ByteMaxValue);
			vector4.X = UnpackUNorm(byteMax, _packedValue);
			vector4.Y = UnpackUNorm(byteMax, _packedValue >> 8);
			vector4.Z = UnpackUNorm(byteMax, _packedValue >> 16);
			vector4.W = UnpackUNorm(byteMax, _packedValue >> 24);
			return vector4;
		}

		//Gets or sets the red component value of this Color. 
		constexpr uint8_t R() const {
			return static_cast<uint8_t>(_packedValue);
		}

		//Gets or sets the red component value of this Color. 
		constexpr void R(uint8_t value) noexcept {
			_packedValue = (_packedValue & 0xFFFFFF00u) | static_cast<uint32_t>(value);
		}

		//Gets or sets the green component value of this Color. 
		constexpr uint8_t G() const {
			return static_cast<uint8_t>(_packedValue >> 8);
		}

		//Gets or sets the green component value of this Color. 
		constexpr void G(uint8_t value) noexcept {
			_packedValue = (_packedValue & 0xFFFF00FFu) | (static_cast<uint32_t>(value) << 8);
		}

		//Gets or sets the blue component value of this Color. 
		constexpr uint8_t B() const {
			return static_cast<uint8_t>(_packedValue >> 16);
		}

		//Gets or sets the blue component value of this Color. 
		constexpr void B(uint8_t value) noexcept {
			_packedValue = (_packedValue & 0xFF00FFFFu) | (static_cast<uint32_t>(value) << 16);
		}

		//Gets or sets the alpha component value. 
		constexpr uint8_t A() const {
			return static_cast<uint8_t>(_packedValue >> 24);
		}

		//Gets or sets the alpha component value. 
		constexpr void A(uint8_t value) noexcept {
			_packedValue = (_packedValue & 0x00FFFFFFu) | (static_cast<uint32_t>(value) << 24);
		}

		//Gets or sets the current color as a packed value.
		constexpr uint32_t PackedValue() const {
			return _packedValue;
		}

		//Gets or sets the current color as a packed value.
		constexpr void PackedValue(uint32_t const& value) {
			_packedValue = value;
		}

		//Linearly interpolate a color.
		static constexpr Color Lerp(Color const& value1, Color const& value2, float amount) {
			const auto _amount = MathHelper::Clamp(amount, 0.0f, 1.0f);
			return Color(
				static_cast<int32_t>(MathHelper::Lerp(value1.R(), value2.R(), _amount)),
				static_cast<int32_t>(MathHelper::Lerp(value1.G(), value2.G(), _amount)),
				static_cast<int32_t>(MathHelper::Lerp(value1.B(), value2.B(), _amount)),
				static_cast<int32_t>(MathHelper::Lerp(value1.A(), value2.A(), _amount)));
		}

		//Multiply each color component by the scale factor.
		static constexpr Color Multiply(Color const& value, float scale) {
			const uint32_t r = value.R();
			const uint32_t g = value.G();
			const uint32_t b = value.B();
			const uint32_t a = value.A();

			scale *= 65536.0f;

			const uint32_t num5 = scale >= 0.0F ? (scale <= 16777215.0F ? static_cast<uint32_t>(scale) : 16777215U) : 0U;

			uint32_t r1 = r * num5 >> 16;
			uint32_t g1 = g * num5 >> 16;
			uint32_t b1 = b * num5 >> 16;
			uint32_t a1 = a * num5 >> 16;

			if (r1 > ByteMaxValue)
				r1 = ByteMaxValue;

			if (g1 > ByteMaxValue)
				g1 = ByteMaxValue;

			if (b1 > ByteMaxValue)
				b1 = ByteMaxValue;

			if (a1 > ByteMaxValue)
				a1 = ByteMaxValue;

			const auto r2 = static_cast<int32_t>(r1);
			const auto g2 = static_cast<int32_t>(g1);
			const auto b2 = static_cast<int32_t>(b1);
			const auto a2 = static_cast<int32_t>(a1);

			Color color;
			color._packedValue = static_cast<uint32_t>(r2 | g2 << 8 | b2 << 16 | a2 << 24);
			return color;
		}

		constexpr bool operator==(Color const& other) const noexcept = default;

		friend constexpr Color operator*(Color const& value, float const& scale) {
			return Color::Multiply(value, scale);
		}

		constexpr operator uint32_t() const {
			return _packedValue;
		}

	private:
		uint32_t _packedValue{ 0 };

		static constexpr int32_t ClampToByte32(int32_t value) noexcept {
			if (value < 0)
				return 0;

			return value > ByteMaxValue ? ByteMaxValue : value;
		}

		static constexpr float UnpackUNorm(uint32_t bitmask, uint32_t value) {
			value &= bitmask;
			return static_cast<float>(value) / static_cast<float>(bitmask);
		}

		static constexpr uint8_t ByteMaxValue = (std::numeric_limits<uint8_t>::max)();
		static constexpr uint32_t UintMaxValue = (std::numeric_limits<uint32_t>::max)();

	public:
		static constexpr Color Transparent() { return Color(0U); }
		static constexpr Color AliceBlue() { return Color(4294965488U); }
		static constexpr Color AntiqueWhite() { return Color(4292340730U); }
		static constexpr Color Aqua() { return Color(4294967040U); }
		static constexpr Color Aquamarine() { return Color(4292149119U); }
		static constexpr Color Azure() { return Color(4294967280U); }
		static constexpr Color Beige() { return Color(4292670965U); }
		static constexpr Color Bisque() { return Color(4291093759U); }
		static constexpr Color Black() { return Color(4278190080U); }
		static constexpr Color BlanchedAlmond() { return Color(4291685375U); }
		static constexpr Color Blue() { return Color(4294901760U); }
		static constexpr Color BlueViolet() { return Color(4293012362U); }
		static constexpr Color Brown() { return Color(4280953509U); }
		static constexpr Color BurlyWood() { return Color(4287084766U); }
		static constexpr Color CadetBlue() { return Color(4288716383U); }
		static constexpr Color Chartreuse() { return Color(4278255487U); }
		static constexpr Color Chocolate() { return Color(4280183250U); }
		static constexpr Color Coral() { return Color(4283465727U); }
		static constexpr Color CornflowerBlue() { return Color(4293760356U); }
		static constexpr Color Cornsilk() { return Color(4292671743U); }
		static constexpr Color Crimson() { return Color(4282127580U); }
		static constexpr Color Cyan() { return Color(4294967040U); }
		static constexpr Color DarkBlue() { return Color(4287299584U); }
		static constexpr Color DarkCyan() { return Color(4287335168U); }
		static constexpr Color DarkGoldenrod() { return Color(4278945464U); }
		static constexpr Color DarkGray() { return Color(4289309097U); }
		static constexpr Color DarkGreen() { return Color(4278215680U); }
		static constexpr Color DarkKhaki() { return Color(4285249469U); }
		static constexpr Color DarkMagenta() { return Color(4287299723U); }
		static constexpr Color DarkOliveGreen() { return Color(4281297749U); }
		static constexpr Color DarkOrange() { return Color(4278226175U); }
		static constexpr Color DarkOrchid() { return Color(4291572377U); }
		static constexpr Color DarkRed() { return Color(4278190219U); }
		static constexpr Color DarkSalmon() { return Color(4286224105U); }
		static constexpr Color DarkSeaGreen() { return Color(4287347855U); }
		static constexpr Color DarkSlateBlue() { return Color(4287315272U); }
		static constexpr Color DarkSlateGray() { return Color(4283387695U); }
		static constexpr Color DarkTurquoise() { return Color(4291939840U); }
		static constexpr Color DarkViolet() { return Color(4292018324U); }
		static constexpr Color DeepPink() { return Color(4287829247U); }
		static constexpr Color DeepSkyBlue() { return Color(4294950656U); }
		static constexpr Color DimGray() { return Color(4285098345U); }
		static constexpr Color DodgerBlue() { return Color(4294938654U); }
		static constexpr Color Firebrick() { return Color(4280427186U); }
		static constexpr Color FloralWhite() { return Color(4293982975U); }
		static constexpr Color ForestGreen() { return Color(4280453922U); }
		static constexpr Color Fuchsia() { return Color(4294902015U); }
		static constexpr Color Gainsboro() { return Color(4292664540U); }
		static constexpr Color GhostWhite() { return Color(4294965496U); }
		static constexpr Color Gold() { return Color(4278245375U); }
		static constexpr Color Goldenrod() { return Color(4280329690U); }
		static constexpr Color Gray() { return Color(4286611584U); }
		static constexpr Color Green() { return Color(4278222848U); }
		static constexpr Color GreenYellow() { return Color(4281335725U); }
		static constexpr Color Honeydew() { return Color(4293984240U); }
		static constexpr Color HotPink() { return Color(4290013695U); }
		static constexpr Color IndianRed() { return Color(4284243149U); }
		static constexpr Color Indigo() { return Color(4286709835U); }
		static constexpr Color Ivory() { return Color(4293984255U); }
		static constexpr Color Khaki() { return Color(4287424240U); }
		static constexpr Color Lavender() { return Color(4294633190U); }
		static constexpr Color LavenderBlush() { return Color(4294308095U); }
		static constexpr Color LawnGreen() { return Color(4278254716U); }
		static constexpr Color LemonChiffon() { return Color(4291689215U); }
		static constexpr Color LightBlue() { return Color(4293318829U); }
		static constexpr Color LightCoral() { return Color(4286611696U); }
		static constexpr Color LightCyan() { return Color(4294967264U); }
		static constexpr Color LightGoldenrodYellow() { return Color(4292016890U); }
		static constexpr Color LightGreen() { return Color(4287688336U); }
		static constexpr Color LightGray() { return Color(4292072403U); }
		static constexpr Color LightPink() { return Color(4290885375U); }
		static constexpr Color LightSalmon() { return Color(4286226687U); }
		static constexpr Color LightSeaGreen() { return Color(4289376800U); }
		static constexpr Color LightSkyBlue() { return Color(4294626951U); }
		static constexpr Color LightSlateGray() { return Color(4288252023U); }
		static constexpr Color LightSteelBlue() { return Color(4292789424U); }
		static constexpr Color LightYellow() { return Color(4292935679U); }
		static constexpr Color Lime() { return Color(4278255360U); }
		static constexpr Color LimeGreen() { return Color(4281519410U); }
		static constexpr Color Linen() { return Color(4293325050U); }
		static constexpr Color Magenta() { return Color(4294902015U); }
		static constexpr Color Maroon() { return Color(4278190208U); }
		static constexpr Color MediumAquamarine() { return Color(4289383782U); }
		static constexpr Color MediumBlue() { return Color(4291624960U); }
		static constexpr Color MediumOrchid() { return Color(4292040122U); }
		static constexpr Color MediumPurple() { return Color(4292571283U); }
		static constexpr Color MediumSeaGreen() { return Color(4285641532U); }
		static constexpr Color MediumSlateBlue() { return Color(4293814395U); }
		static constexpr Color MediumSpringGreen() { return Color(4288346624U); }
		static constexpr Color MediumTurquoise() { return Color(4291613000U); }
		static constexpr Color MediumVioletRed() { return Color(4286911943U); }
		static constexpr Color MidnightBlue() { return Color(4285536537U); }
		static constexpr Color MintCream() { return Color(4294639605U); }
		static constexpr Color MistyRose() { return Color(4292994303U); }
		static constexpr Color Moccasin() { return Color(4290110719U); }
		static constexpr Color NavajoWhite() { return Color(4289584895U); }
		static constexpr Color Navy() { return Color(4286578688U); }
		static constexpr Color OldLace() { return Color(4293326333U); }
		static constexpr Color Olive() { return Color(4278222976U); }
		static constexpr Color OliveDrab() { return Color(4280520299U); }
		static constexpr Color Orange() { return Color(4278232575U); }
		static constexpr Color OrangeRed() { return Color(4278207999U); }
		static constexpr Color Orchid() { return Color(4292243674U); }
		static constexpr Color PaleGoldenrod() { return Color(4289390830U); }
		static constexpr Color PaleGreen() { return Color(4288215960U); }
		static constexpr Color PaleTurquoise() { return Color(4293848751U); }
		static constexpr Color PaleVioletRed() { return Color(4287852763U); }
		static constexpr Color PapayaWhip() { return Color(4292210687U); }
		static constexpr Color PeachPuff() { return Color(4290370303U); }
		static constexpr Color Peru() { return Color(4282353101U); }
		static constexpr Color Pink() { return Color(4291543295U); }
		static constexpr Color Plum() { return Color(4292714717U); }
		static constexpr Color PowderBlue() { return Color(4293320880U); }
		static constexpr Color Purple() { return Color(4286578816U); }
		static constexpr Color Red() { return Color(4278190335U); }
		static constexpr Color RosyBrown() { return Color(4287598524U); }
		static constexpr Color RoyalBlue() { return Color(4292962625U); }
		static constexpr Color SaddleBrown() { return Color(4279453067U); }
		static constexpr Color Salmon() { return Color(4285694202U); }
		static constexpr Color SandyBrown() { return Color(4284523764U); }
		static constexpr Color SeaGreen() { return Color(4283927342U); }
		static constexpr Color SeaShell() { return Color(4293850623U); }
		static constexpr Color Sienna() { return Color(4281160352U); }
		static constexpr Color Silver() { return Color(4290822336U); }
		static constexpr Color SkyBlue() { return Color(4293643911U); }
		static constexpr Color SlateBlue() { return Color(4291648106U); }
		static constexpr Color SlateGray() { return Color(4287660144U); }
		static constexpr Color Snow() { return Color(4294638335U); }
		static constexpr Color SpringGreen() { return Color(4286578432U); }
		static constexpr Color SteelBlue() { return Color(4290019910U); }
		static constexpr Color Tan() { return Color(4287411410U); }
		static constexpr Color Teal() { return Color(4286611456U); }
		static constexpr Color Thistle() { return Color(4292394968U); }
		static constexpr Color Tomato() { return Color(4282868735U); }
		static constexpr Color Turquoise() { return Color(4291878976U); }
		static constexpr Color Violet() { return Color(4293821166U); }
		static constexpr Color Wheat() { return Color(4289978101U); }
		static constexpr Color White() { return Color((std::numeric_limits<uint32_t>::max)()); }
		static constexpr Color WhiteSmoke() { return Color(4294309365U); }
		static constexpr Color Yellow() { return Color(4278255615U); }
		static constexpr Color YellowGreen() { return Color(4281519514U); }
	};
}

//////////////////////////////////////////////////////////////////
// CURVE														//
//////////////////////////////////////////////////////////////////
namespace Xna {
	//////////////////////////////////////////////////////////////////
	// ENUMS														//
	//////////////////////////////////////////////////////////////////

	//Specifies different tangent types to be calculated for CurveKey points in a Curve. 
	enum class CurveTangent {
		//A Flat tangent always has a value equal to zero
		Flat,
		//A Linear tangent at a CurveKey is equal to the difference between its Value and the Value of the preceding or succeeding CurveKey.
		Linear,
		//A Smooth tangent smooths the inflection between a TangentIn and TangentOut by taking into account the values of both neighbors of the CurveKey.
		Smooth,
	};

	//Defines how the value of a Curve will be determined for positions before the first point on the Curve or after the last point on the Curve. 
	enum class CurveLoopType {
		//The Curve will evaluate to its first key for positions before the first point in the Curve and to the last key for positions after the last point.
		Constant,
		//Positions specified past the ends of the curve will wrap around to the opposite side of the Curve.
		Cycle,
		//Positions specified past the ends of the curve will wrap around to the opposite side of the Curve. The value will be offset by the difference between the values of the first and last CurveKey multiplied by the number of times the position wraps around. If the position is before the first point in the Curve, the difference will be subtracted from its value; otherwise, the difference will be added. 
		CycleOffset,
		//Positions specified past the ends of the Curve act as an offset from the same side of the Curve toward the opposite side.
		Oscillate,
		//Linear interpolation will be performed to determine the value.
		Linear,
	};

	//Defines the continuity of CurveKeys on a Curve. 
	enum class CurveContinuity {
		//Interpolation can be used between this CurveKey and the next.
		Smooth,
		//Interpolation cannot be used between this CurveKey and the next. Specifying a position between the two points returns this point.
		Step,
	};

	//////////////////////////////////////////////////////////////////
	// CURVE KEY													//
	//////////////////////////////////////////////////////////////////

	//Represents a point in a multi-point curve.
	struct CurveKey final {
		//Initializes a new instance of CurveKey.
		constexpr CurveKey() noexcept = default;

		//Initializes a new instance of CurveKey.
		constexpr CurveKey(CurveKey const&) noexcept = default;

		//Initializes a new instance of CurveKey.
		constexpr CurveKey(float position, float value, float tangentIn, float tangentOut, CurveContinuity continuity) noexcept :
			Position(position), Value(value), TangentOut(tangentOut), TangentIn(tangentIn), Continuity(continuity) {}

		//Position of the CurveKey in the curve.
		float Position{ 0.0f };
		//Describes the value of this point.
		float Value{ 0.0f };
		//Describes the tangent when leaving this point to the next point in the curve.
		float TangentOut{ 0.0f };
		//Describes the tangent when approaching this point from the previous point in the curve
		float TangentIn{ 0.0f };
		//Describes whether the segment between this point and the next point in the curve is discrete or continuous.
		CurveContinuity Continuity{ CurveContinuity::Smooth };

		[[nodiscard]] constexpr bool operator==(const CurveKey& other) const noexcept = default;

		[[nodiscard]] constexpr bool operator<(CurveKey const& other) const noexcept {
			return Position < other.Position;
		}
	};

	//Contains the CurveKeys making up a Curve. 
	struct CurveKeyCollection final {
		//Initializes a new instance of CurveKey.
		constexpr CurveKeyCollection() noexcept = default;

		//Determines the index of a CurveKey in the CurveKeyCollection.
		[[nodiscard]] constexpr int IndexOf(CurveKey const& item) const noexcept {
			if (keys.empty())
				return -1;

			auto it = std::find(keys.begin(), keys.end(), item);

			if (it == keys.end())
				return -1;

			auto value = std::distance(keys.begin(), it);

			return static_cast<int>(value);
		}

		//Removes the CurveKey at the specified index.
		constexpr void RemoveAt(size_t index) noexcept {
			if (keys.empty())
				return;

			if (index >= keys.size())
				index = keys.size() - 1;

			keys.erase(keys.begin() + index);
			isCachedAvailable = false;
		}

		//Adds a CurveKey to the CurveKeyCollection.
		constexpr void Add(CurveKey const& item) {
			auto it = std::lower_bound(
				keys.begin(),
				keys.end(),
				item,
				[](CurveKey const& a, CurveKey const& b) {
					return a.Position < b.Position;
				});

			while (it != keys.end() && (*it).Position == item.Position) {
				++it;
			}

			keys.insert(it, item);

			isCachedAvailable = false;
		}

		//Removes all CurveKeys from the CurveKeyCollection.
		constexpr void Clear() noexcept {
			keys.clear();
			timeRange = 0.0f;
			invTimeRange = 0.0f;
			isCachedAvailable = false;
		}

		//Determines whether the CurveKeyCollection contains a specific CurveKey.
		[[nodiscard]] constexpr bool Contains(CurveKey const& item) const noexcept {
			if (keys.empty())
				return false;

			return std::find(keys.begin(), keys.end(), item) != keys.end();
		}

		//Gets the number of elements contained in the CurveKeyCollection.
		[[nodiscard]] constexpr size_t Count() const noexcept { return keys.size(); }

		//Removes the first occurrence of a specific CurveKey from the CurveKeyCollection.
		constexpr bool Remove(CurveKey const& item) noexcept {
			if (keys.empty())
				return false;

			auto it = std::find(keys.begin(), keys.end(), item);

			if (it == keys.end())
				return false;

			keys.erase(it);
			isCachedAvailable = false;
			return true;
		}

		//Gets or sets the element at the specified index.
		[[nodiscard]] constexpr CurveKey* operator[](size_t index) noexcept {
			if (keys.empty())
				return nullptr;

			if (index >= keys.size())
				index = keys.size() - 1;

			return &keys[index];
		}

		//Gets the element at the specified index.
		[[nodiscard]] constexpr const CurveKey* operator[](size_t index) const noexcept {
			if (keys.empty())
				return nullptr;

			if (index >= keys.size())
				index = keys.size() - 1;

			return &keys[index];
		}

		[[nodiscard]] constexpr bool IsCachedAvailable() const noexcept { return isCachedAvailable; }
		[[nodiscard]] constexpr float TimeRange() const noexcept { return timeRange; }
		[[nodiscard]] constexpr float InvTimeRange() const noexcept { return invTimeRange; }

		constexpr void ComputeCacheValues() const noexcept {
			timeRange = 0.0f;
			invTimeRange = 0.0f;

			if (!keys.empty()) {
				timeRange = keys[keys.size() - 1].Position - keys[0].Position;

				if (timeRange > std::numeric_limits<float>::denorm_min())
					invTimeRange = 1.0f / timeRange;
			}

			isCachedAvailable = true;
		}

	private:
		std::vector<CurveKey> keys;

		mutable float timeRange{ 0.0f };
		mutable float invTimeRange{ 0.0f };
		mutable bool isCachedAvailable{ true };
	};

	//////////////////////////////////////////////////////////////////
	// CURVE														//
	//////////////////////////////////////////////////////////////////

	//Stores an arbitrary collection of 2D CurveKey points, and provides methods for evaluating features of the curve they define.
	struct Curve final {
		//Specifies how to handle weighting values that are less than the first control point in the curve.
		CurveLoopType PreLoop{ CurveLoopType::Constant };
		//Specifies how to handle weighting values that are greater than the last control point in the curve.
		CurveLoopType PostLoop{ CurveLoopType::Constant };
		//The points that make up the curve.
		CurveKeyCollection Keys{};

		//Initializes a new instance of Curve.
		constexpr Curve() noexcept = default;

		//Gets a value indicating whether the curve is constant.
		[[nodiscard]] constexpr bool IsConstant() const noexcept { return Keys.Count() <= 1; }

		//Computes all tangents for all CurveKeys in the Curve. 
		constexpr void ComputeTangents(CurveTangent tangentType) noexcept {
			ComputeTangents(tangentType, tangentType);
		}

		//Computes all tangents for all CurveKeys in the Curve. 
		constexpr void ComputeTangents(CurveTangent tangentInType, CurveTangent tangentOutType) noexcept {
			for (size_t keyIndex = 0; keyIndex < Keys.Count(); ++keyIndex)
				ComputeTangent(keyIndex, tangentInType, tangentOutType);
		}

		//Finds the value at a position on the Curve.
		[[nodiscard]] constexpr float Evaluate(float position) const noexcept {
			if (Keys.Count() == 0)
				return 0.0f;
			if (Keys.Count() == 1)
				return Keys[0]->Value;

			const auto* key1 = Keys[0];
			const auto* key2 = Keys[Keys.Count() - 1];
			float t = position;
			float num1 = 0.0f;

			if (t < key1->Position) {
				if (PreLoop == CurveLoopType::Constant)
					return key1->Value;

				if (PreLoop == CurveLoopType::Linear)
					return key1->Value - key1->TangentIn * (key1->Position - t);

				if (!Keys.IsCachedAvailable())
					Keys.ComputeCacheValues();

				float num2 = CalcCycle(t);
				float num3 = t - (key1->Position + num2 * Keys.TimeRange());

				if (PreLoop == CurveLoopType::Cycle) {
					t = key1->Position + num3;
				}
				else if (PreLoop == CurveLoopType::CycleOffset) {
					t = key1->Position + num3;
					num1 = (key2->Value - key1->Value) * num2;
				}
				else {
					t = (static_cast<int32_t>(num2) & 1) != 0 ? key2->Position - num3 : key1->Position + num3;
				}
			}
			else if (key2->Position < t) {
				if (PostLoop == CurveLoopType::Constant)
					return key2->Value;

				if (PostLoop == CurveLoopType::Linear)
					return key2->Value - key2->TangentOut * (key2->Position - t);

				if (!Keys.IsCachedAvailable())
					Keys.ComputeCacheValues();

				float num4 = CalcCycle(t);
				float num5 = t - (key1->Position + num4 * Keys.TimeRange());

				if (PostLoop == CurveLoopType::Cycle) {
					t = key1->Position + num5;
				}
				else if (PostLoop == CurveLoopType::CycleOffset) {
					t = key1->Position + num5;
					num1 = (key2->Value - key1->Value) * num4;
				}
				else {
					t = (static_cast<int32_t>(num4) & 1) != 0 ? key2->Position - num5 : key1->Position + num5;
				}
			}

			CurveKey k0{};
			CurveKey k1{};
			float segment = FindSegment(t, k0, k1);
			return num1 + Curve::Hermite(k0, k1, segment);
		}

	private:
		constexpr void ComputeTangent(size_t keyIndex, CurveTangent tangentType) noexcept {
			ComputeTangent(keyIndex, tangentType, tangentType);
		}

		constexpr void ComputeTangent(size_t keyIndex, CurveTangent tangentInType, CurveTangent tangentOutType) noexcept {
			if (Keys.Count() <= keyIndex)
				return;

			auto* key = Keys[keyIndex];
			auto num1 = key->Position;
			auto num2 = key->Position;
			auto num3 = key->Position;
			auto num5 = key->Value;
			auto num6 = key->Value;
			auto num7 = key->Value;

			if (keyIndex > 0) {
				num3 = Keys[keyIndex - 1]->Position;
				num7 = Keys[keyIndex - 1]->Value;
			}
			if (keyIndex + 1 < Keys.Count()) {
				num1 = Keys[keyIndex + 1]->Position;
				num5 = Keys[keyIndex + 1]->Value;
			}

			constexpr float eps = std::numeric_limits<float>::epsilon();

			switch (tangentInType) {
			case CurveTangent::Linear: {
				key->TangentIn = num6 - num7;
				break;
			}
			case CurveTangent::Smooth: {
				const auto num8 = num1 - num3;
				const auto num9 = num5 - num7;
				if (MathHelper::Abs(num9) >= eps && num8 > eps)
					key->TangentIn = num9 * MathHelper::Abs(num3 - num2) / num8;
				else
					key->TangentIn = 0.0f;
				break;
			}
			default: {
				key->TangentIn = 0.0f;
				break;
			}
			}

			switch (tangentOutType) {
			case CurveTangent::Linear: {
				key->TangentOut = num5 - num6;
				break;
			}
			case CurveTangent::Smooth: {
				const auto num10 = num1 - num3;
				const auto num11 = num5 - num7;
				if (MathHelper::Abs(num11) >= eps && num10 > eps)
					key->TangentOut = num11 * MathHelper::Abs(num1 - num2) / num10;
				else
					key->TangentOut = 0.0f;
				break;
			}
			default: {
				key->TangentOut = 0.0f;
				break;
			}
			}
		}

		[[nodiscard]] constexpr float CalcCycle(float t) const noexcept {
			const auto num = (t - Keys[0]->Position) * Keys.InvTimeRange();
			auto cycle = static_cast<float>(static_cast<int32_t>(num));

			if (num < 0.0f)
				--cycle;

			return cycle;
		}

		[[nodiscard]] constexpr float FindSegment(float t, CurveKey& k0, CurveKey& k1) const noexcept {
			float segment = t;
			k0 = *Keys[0];

			for (size_t index = 1; index < Keys.Count(); ++index) {
				k1 = *Keys[index];
				if (k1.Position >= t) {
					const auto position1 = k0.Position;
					const auto position2 = k1.Position;
					const auto num2 = position2 - position1;
					segment = 0.0f;
					if (num2 > 1e-10f)
						segment = (t - position1) / num2;
					break;
				}
				k0 = k1;
			}
			return segment;
		}

		[[nodiscard]] static constexpr float Hermite(CurveKey const& k0, CurveKey const& k1, float t) noexcept {
			if (k0.Continuity == CurveContinuity::Step)
				return t >= 1.0f ? k1.Value : k0.Value;

			const auto num1 = t * t;
			const auto num2 = num1 * t;
			const auto internalValue1 = k0.Value;
			const auto internalValue2 = k1.Value;
			const auto tangentOut = k0.TangentOut;
			const auto tangentIn = k1.TangentIn;
			return (internalValue1 * (2.0f * num2 - 3.0f * num1 + 1.0f)
				+ internalValue2 * (-2.0f * num2 + 3.0f * num1)
				+ tangentOut * (num2 - 2.0f * num1 + t) + tangentIn * (num2 - num1));
		}
	};
}