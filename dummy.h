#pragma once
#include <Novice.h>

class Dummy
{
public:
	Dummy();
	void Update();
	void Draw() const;

	bool IsHit(float x, float y, float w, float h) const;
	void TakeHit(int damage);

private:
	static constexpr int kHitFlashFrames = 10;

	float x_ = 900.0f;
	float y_ = 512.0f;
	float w_ = 128.0f;
	float h_ = 128.0f;

	int hitTimer_ = 0;
	int lastDamage_ = 0;
	int totalDamage_ = 0;
	int hitCount_ = 0;
	int dummyTextureHandle1_ = -1;
	int dummyTextureHandle2_ = -1;
};

