#include "ParticleSystem.h"

ParticleSystem::ParticleSystem()
{
	m_ParticlePool.resize(200);//初始化粒子池数组大小
}

void ParticleSystem::Emit(const ParticleProps& particleProps)//粒子发射函数,粒子
{
	Particle& particle = m_ParticlePool[m_PoolIndex];
	particle.Active = true;
	particle.Position = particleProps.Position;
	/*particle.Rotation = Random::Float() * 2.0f * 3.14159265358979323846f;*/

	// Velocity速度,每个粒子的加速度随机，粒子模拟形状和粒子的设定值有关，这里因为设定值不同，可能导致粒子只向一边移动，如果将VelocityVariation改很大，粒子就变成了模拟烟花
	particle.Velocity = particleProps.Velocity;
	particle.Velocity.x += particleProps.VelocityVariation.x * (Random::Float() - 0.5f);
	particle.Velocity.y += particleProps.VelocityVariation.y * (Random::Float() - 0.5f);//(Random::Float() - 0.5f)变为[-0.5.0.5]区间的随机数

	// Color
	particle.ColorBegin = particleProps.ColorBegin;
	particle.ColorEnd = particleProps.ColorEnd;

	// Size
	particle.SizeBegin = particleProps.SizeBegin + particleProps.SizeVariation * (Random::Float() - 0.5f);
	particle.SizeEnd = particleProps.SizeEnd;

	// Life
	particle.LifeTime = particleProps.LifeTime;
	particle.LifeRemaining = particleProps.LifeTime;

	m_PoolIndex = --m_PoolIndex % m_ParticlePool.size();//每次Emit只发射一个粒子，每次通过循环索引不断发送粒子池中的粒子
}

void ParticleSystem::OnUpdate(float ts)
{
	for (auto& particle : m_ParticlePool)
	{

		if (!particle.Active)
			continue;

		if (particle.LifeRemaining <= 0.0f)
		{
			particle.Active = false;
			continue;
		}

		particle.LifeRemaining -= ts;//粒子生存保留时间，随帧递减
		particle.Position += particle.Velocity * (float)ts;
		/*particle.Rotation += 0.01f * ts;*/

	}
}

void ParticleSystem::OnRender()
{
	for (auto& particle : m_ParticlePool)
	{
		if (!particle.Active)
			continue;
		//粒子随着时间推移逐渐淡化颜色
		float life = particle.LifeRemaining / particle.LifeTime;//粒子留着屏幕时候和粒子预定存活时间之比
		vec4 color = Lerp(particle.ColorEnd, particle.ColorBegin, life);
		color.a = color.a * life;//a为粒子透明度

		float size = Lerp(particle.SizeEnd, particle.SizeBegin, life);//利用线性插值实现粒子大小随时间变小

		DrawQuad(particle.Position, { size, size }, color);//原先渲染为正方形的粒子，但是easyx没有旋转函数，所以粒子形状改为了圆形
	}

}

void ParticleSystem::DrawQuad(const vec2& position, const vec2& size, const vec4& color)//使用该函数的时候，记得easyx的初始化
{
	// EasyX 不支持旋转矩形 → 简化为不旋转矩形
	int x = (int)position.x;
	int y = (int)position.y;
	int halfW = (int)(size.x * 0.5f);
	int halfH = (int)(size.y * 0.5f);

	COLORREF col = RGB(
		(int)(color.r * 255),
		(int)(color.g * 255),
		(int)(color.b * 255)
	);

	setfillcolor(col);
	setlinecolor(col);

	//// alpha 模拟（EasyX 不原生支持）
	//setbkcolor(BLACK);

	solidrectangle(
		x - halfW,
		y - halfH,
		x + halfW,
		y + halfH
	);
}


float ParticleSystem::GetDeltaTime()
{
	static clock_t lastTime = clock();
	clock_t currentTime = clock();
	float delta = float(currentTime - lastTime) / CLOCKS_PER_SEC;
	lastTime = currentTime;
	return delta;
	
}


