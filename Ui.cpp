#include "UI.h"

namespace
{
	const int kSrcSize = 64;     
	const int kDrawSize = 64;    
	const int kMargin = 64;      
	const int kFrameInterval = 6;

	const int kToBow[5]   = { 0, 1, 2, 3, 2 };
	const int kToSword[5] = { 2, 3, 0, 1, 0 };
}

WeaponUI::WeaponUI()
{
	texture_ = Novice::LoadTexture("./Resources/switching.png");
}

void WeaponUI::Update(WeaponType currentWeapon)
{
	if (currentWeapon != WeaponType::Sword && currentWeapon != WeaponType::Bow) {
		return;
	}

	if (currentWeapon != shown_) {
		shown_ = currentWeapon;
		const int* src = (shown_ == WeaponType::Bow) ? kToBow : kToSword;
		for (int i = 0; i < kMaxSeq; i++) {
			sequence_[i] = src[i];
		}
		seqLength_ = kMaxSeq;
		seqIndex_ = 0;
		timer_ = 0;
		isPlaying_ = true;
		frame_ = sequence_[0];
	}

	if (!isPlaying_) return;

	timer_++;
	if (timer_ >= kFrameInterval) {
		timer_ = 0;
		seqIndex_++;
		if (seqIndex_ >= seqLength_) {
			isPlaying_ = false;
		} else {
			frame_ = sequence_[seqIndex_];
		}
	}
}

void WeaponUI::Draw() const
{
	int left = 1280 - kDrawSize - kMargin;
	int top = kMargin;

	Novice::DrawQuad(
		left, top,
		left + kDrawSize, top,
		left, top + kDrawSize,
		left + kDrawSize, top + kDrawSize,
		frame_ * kSrcSize, 0,
		kSrcSize, kSrcSize,
		texture_, WHITE);
}