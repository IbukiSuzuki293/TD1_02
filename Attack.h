#pragma once
#include "Vector2.h"
#include <Novice.h>

enum class WeaponType {
	Sword,
	Bow,
	PileBunker,
	kCount
};

struct WeaponData {
	const char* name;
	int damage;
	int startupFrames;  // 前隙
	int activeFrames;   // 持続
	int recoveryFrames; // 後隙
	float width;        // 当たり判定の幅
	float height;       // 当たり判定の高さ
};

struct Arrow {
	Vector2 pos;
	Vector2 vel;
	Vector2 size;
	int damage;
	bool isActive = false;
};

class Attack
{
public:
	Attack();

	void Initialize();

	static constexpr int kMaxArrows = 10;
	static constexpr int kMaxCombo = 3;

	void SetWeapon(WeaponType type);
	void NextWeapon();
	WeaponType GetWeapon() const { return weapon_; }

	void Start();        // 通常攻撃開始
	void StartSpecial(); // 必殺技開始(Hキー)
	void Update(const Vector2& playerPos, const Vector2& playerSize, float facing);
	void Draw(const Vector2& playerPos, const Vector2& playerSize, float facing, bool hideMelee = false) const;

	bool IsAttacking() const;        // 前隙〜後隙のどこか
	bool IsRecovery() const { return state_ == State::Recovery; }
	bool IsSpecialAttacking() const; // 必殺技による硬直中かどうか
	bool IsHitboxActive() const;     // 当たり判定が出ている間だけtrue
	int GetDamage() const;
	int GetComboCount() const { return comboCount_; }
	const WeaponData& GetWeaponData() const;

	// プレイヤー位置と向きから当たり判定の矩形を取得
	void GetHitbox(const Vector2& playerPos, const Vector2& playerSize, float facing, Vector2& outPos, Vector2& outSize) const;

	Arrow* GetArrows() { return arrows_; }
	const Arrow* GetArrows() const { return arrows_; }

	// 1回の振りで同じ敵に複数回当たらないようにする
	bool HasHit() const { return hasHit_; }
	void MarkHit() { hasHit_ = true; }

	static constexpr int kArrowHitCount = 3;
	static void GetArrowHitboxes(const Arrow& arrow, Vector2 outPos[kArrowHitCount], Vector2& outSize);

	static constexpr int kPileGaugeMax = 30; // 頭に何回当てれば溜まるか
	void AddPileGauge(int amount);
	void ResetPileGauge() { pileGauge_ = 0; }
	bool CanUseSpecial() const { return pileGauge_ >= kPileGaugeMax; }
	int GetPileGauge() const { return pileGauge_; }
private:
	void SpawnArrows(const Vector2& playerPos, const Vector2& playerSize, float facing);

	enum class State { Idle, Startup, Active, Recovery };

	WeaponType weapon_ = WeaponType::Sword;
	WeaponType prevWeapon_ = WeaponType::Sword; // 必殺技前に持っていた武器を記憶
	State state_ = State::Idle;
	int timer_ = 0;
	int comboCount_ = 0;
	int swordTexture_ = -1;
	int pileTexture_ = -1;
	int arrowTexture_ = -1;
	int swordSe_ = -1;
	int bowSe_ = -1;
	int pileSe_ = -1;
	int pileGauge_ = 0;
	bool hasHit_ = false;

	Arrow arrows_[kMaxArrows];
};