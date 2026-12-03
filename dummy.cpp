#include "dummy.h"

Dummy::Dummy() 
{
	dummyTextureHandle1_ = Novice::LoadTexture("./Resources/dummy1.png");
	dummyTextureHandle2_ = Novice::LoadTexture("./Resources/dummy2.png");
}

void Dummy::Update()
{
	if (hitTimer_ > 0) hitTimer_--;
}

void Dummy::Draw() const
{
	if (hitTimer_ > 0) 
	{
		Novice::DrawSprite((int)x_, (int)y_, dummyTextureHandle2_, 1.0f, 1.0f, 0.0f, WHITE);
	}
	else
	{
		Novice::DrawSprite((int)x_, (int)y_, dummyTextureHandle1_, 1.0f, 1.0f, 0.0f, WHITE);
	}	
}

bool Dummy::IsHit(float x, float y, float w, float h) const
{
	return x < x_ + w_ && x + w > x_ && y < y_ + h_ && y + h > y_;
}

void Dummy::TakeHit(int damage)
{
	hitTimer_ = kHitFlashFrames;
	lastDamage_ = damage;
	totalDamage_ += damage;
	hitCount_++;
}