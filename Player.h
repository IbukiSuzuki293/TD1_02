#pragma once
#include <Novice.h>
#include "Vector2.h"
#include "Attack.h"
#include "MapChip.h"

class Player
{
public:
	Player();
	void Move(const Vector2& delta);
	void Jump();
	void Dodge(float facing);
	void Update(MapChip& mapChip);
	void AnimUpdate();
	void Draw(float facing, int combo) const;
	Vector2 GetPos() const { return pos_; }
	Vector2 GetSize() const { return size_; }
	void GetHitbox(Vector2& outPos, Vector2& outSize) const
	{
		outPos = pos_;
		outSize = size_;
	}
	bool IsDodging() const { return isDodging_; }
	void SetAttackingMotion(bool isAttacking, WeaponType weaponType, bool isRecovery = false);
	int GetComboCount() const { return comboCount_; }
	int GetHp() const { return hp_; }
	int GetMaxHp() const { return kMaxHp; }
	void TakeDamage(int damage)
	{
		hp_ -= damage;
		if (hp_ < 0) hp_ = 0;
	}
	
private:
	enum class AnimaState
	{
		stand,
		walk,
		dodge,
		up,
		down,
		sword,
		bow,
		pile,
	};

	AnimaState animaState_ = AnimaState::stand;
	const float kGroundY_ = 128.0f;
	Vector2 size_ = { 64.0f, 64.0f };
	Vector2 pos_{ 640.0f, kGroundY_ };
	float velocityY_ = 0.0f;
	bool isGrounded_ = true;
	static constexpr int kMaxHp = 8;
	int hp_ = kMaxHp;
	bool isDodging_ = false;
	bool isAttacking_ = false;
	bool isRecovery_ = false;
	WeaponType weaponType_ = WeaponType::Sword;
	bool isMoving_ = false;
	int dodgeTimer_ = 0;
	int dodgeCooldown_ = 0;
	float dodgeDir_ = 1.0f;
	int textureHandle_ = -1;
	int textureHandleStand_ = -1;
	int textureHandleRun_ = -1;
	int textureHandleDodge_ = -1;
	int textureHandleUp_ = -1;
	int textureHandleDown_ = -1;
	int textureHandleSword_ = -1;
	int textureHandleBow_ = -1;
	int textureHandlePile_ = -1;
	int textureHandleChange_ = -1;
	int animTimer_ = 0;
	int animFrame_ = 0;
	int comboCount_ = 0;
	const int kMaxCombo = 3;
	static constexpr int kAnimInterval_ = 15;
	static constexpr int kSrcWidth_ = 64;
	static constexpr int kSrcHeight_ = 64;
	static constexpr int kMaxAnimFrames_ = 4;
	
	float moveInputX_ = 0.0f;
};


