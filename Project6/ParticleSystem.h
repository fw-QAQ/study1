#pragma once
#include "Random.h"
#include"vec.h"
#include <ctime>
#include<graphics.h>

struct ParticleProps//每个粒子为一个小矩阵-粒子点
{
	vec2 Position;
	vec2 Velocity, VelocityVariation;
	vec4 ColorBegin, ColorEnd;
	float SizeBegin, SizeEnd, SizeVariation;
	float LifeTime = 1.0f;
};

class ParticleSystem
{
public:
	ParticleSystem();

	void Emit(const ParticleProps& particleProps);

	void OnUpdate(float ts);
	void OnRender();
	void DrawQuad(const vec2& position, const vec2& size, const vec4& color);
	float GetDeltaTime();

private:
	struct Particle
	{
		vec2 Position;
		vec2 Velocity;
		vec4 ColorBegin, ColorEnd;
		float Rotation = 0.0f;
		float SizeBegin, SizeEnd;

		float LifeTime = 1.0f;//粒子留在屏幕时间
		float LifeRemaining = 0.0f;//粒子从发射开始已经存在时长

		bool Active = false;
	};
	std::vector<Particle> m_ParticlePool;//粒子池
	uint32_t m_PoolIndex = 199;
public:
	
};

//一些粒子的模板，烟花-火焰，
struct ParticleFactory
{
	static inline ParticleProps Fireworks(float x, float y)
	{
		ParticleProps p;
		p.Position = { x, y };
		p.Velocity = { 0.0f, -100.0f };
		p.VelocityVariation = { 500.0f, 500.0f };
		p.ColorBegin = { 1.0f, 0.5f, 0.2f, 1.0f };
		p.ColorEnd = { 0.8f, 0.8f, 0.8f, 1.0f };
		p.SizeBegin = 8.0f;
		p.SizeEnd = 1.0f;
		p.SizeVariation = 4.0f;
		p.LifeTime = 1.0f;
		return p;
	}

	static inline ParticleProps Flame(float x, float y)
	{
		ParticleProps p;
		p.Position = { x, y };
		p.Velocity = { 0.0f, -100.0f };
		p.VelocityVariation = { 50.0f, 50.0f };
		p.ColorBegin = { 1.0f, 0.5f, 0.2f, 1.0f };
		p.ColorEnd = { 0.8f, 0.8f, 0.8f, 1.0f };
		p.SizeBegin = 8.0f;
		p.SizeEnd = 1.0f;
		p.SizeVariation = 4.0f;
		p.LifeTime = 1.0f;
		return p;
	}
};