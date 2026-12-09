#pragma once
#include <Novice.h>
#include "Attack.h"

class WeaponUI
{
public:
	WeaponUI();
	void Update(WeaponType currentWeapon);
	void Draw() const;

private:
	static constexpr int kMaxSeq = 5;

	WeaponType shown_ = WeaponType::Sword;
	int sequence_[kMaxSeq] = {};
	int seqLength_ = 0;
	int seqIndex_ = 0;
	int timer_ = 0;
	bool isPlaying_ = false;
	int frame_ = 0;
	int texture_ = -1;
	int texturePile_ = -1;
};

class Hp
{
public:
	Hp();
	void Draw(int currentHp, int maxHp) const;

private:
	int texture_ = -1;
};

class PileUI
{
public:
	PileUI();
	void Draw(int gauge, int maxGauge) const;

private:
	int texture_ = -1;
};

