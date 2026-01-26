#pragma once

 struct vec2
{
	float x = 0.0f, y = 0.0f;

	vec2() = default;
	vec2(float x, float y) : x(x), y(y) {}

	vec2 operator+(const vec2& other) const
	{
		return { x + other.x, y + other.y };
	}

	vec2 operator*(float scalar) const
	{
		return { x * scalar, y * scalar };
	}

	vec2& operator+=(const vec2& other)
	{
		x += other.x;
		y += other.y;
		return *this;
	}
};

 struct vec4
{
	float r = 1, g = 1, b = 1, a = 1;//a未透明度

	vec4() = default;
	vec4(float r, float g, float b, float a = 1.0f)
		: r(r), g(g), b(b), a(a) {
	}
};

template<typename T>
T Lerp(const T& a, const T& b, float t)
{
	return a + (b - a) * t;
}

// vec4 特化
inline vec4 Lerp(const vec4& a, const vec4& b, float t)//线性插值函数
{
	return {
		a.r + (b.r - a.r) * t,
		a.g + (b.g - a.g) * t,
		a.b + (b.b - a.b) * t,
		a.a + (b.a - a.a) * t
	};
}