#include "Attack.h"
#include <math.h>

namespace {
	const float kPi = 3.14159265f;

	const WeaponData kWeapons[(int)WeaponType::kCount] = {
		//  名前       攻撃力 前隙 持続  後隙      幅    高さ
		{ "Sword",        30,    0,  10,   14,  64.0f,  64.0f },
		{ "Bow",          10,   10,   4,   10,  48.0f,  16.0f },
		{ "PileBunker",  200,   20,  20,   40,  64.0f,  64.0f },
	};

	const int kSwordSize = 64, kSwordFrame = 3;
	const int kPileSrcW = 64, kPileSrcH = 64;
	const int kArrowSrcW = 48, kArrowSrcH = 16;

	void DrawTexture(int tex, int x, int y, int w, int h, bool flip, int srcX, int srcY, int srcW, int srcH)
	{
		int x1 = x, x2 = x + w;
		if (flip) { x1 = x + w; x2 = x; }

		Novice::DrawQuad(x1, y, x2, y, x1, y + h, x2, y + h, srcX, srcY, srcW, srcH, tex, WHITE);
	}

	void DrawArrowRotated(int tex, const Arrow& a, int srcW, int srcH)
	{
		float len = sqrtf(a.vel.x * a.vel.x + a.vel.y * a.vel.y);
		if (len <= 0.0f) return;

		// スクリーン座標系での進行方向(y反転)
		float ux = a.vel.x / len;
		float uy = -a.vel.y / len;
		// 画像の「下」方向。左向きのときは上下が逆さまにならないよう反転
		float px = -uy, py = ux;
		if (a.vel.x < 0.0f) { px = -px; py = -py; }

		float hw = a.size.x * 0.5f;
		float hh = a.size.y * 0.5f;
		float cx = a.pos.x + hw;
		float cy = (800.0f - a.pos.y) + hh;

		int x1 = (int)lroundf(cx - ux * hw - px * hh), y1 = (int)lroundf(cy - uy * hw - py * hh); // 左上
		int x2 = (int)lroundf(cx + ux * hw - px * hh), y2 = (int)lroundf(cy + uy * hw - py * hh); // 右上
		int x3 = (int)lroundf(cx - ux * hw + px * hh), y3 = (int)lroundf(cy - uy * hw + py * hh); // 左下
		int x4 = (int)lroundf(cx + ux * hw + px * hh), y4 = (int)lroundf(cy + uy * hw + py * hh); // 右下

		Novice::DrawQuad(x1, y1, x2, y2, x3, y3, x4, y4, 0, 0, srcW, srcH, tex, WHITE);
	}
}

Attack::Attack()
{
	swordTexture_ = Novice::LoadTexture("./Resources/slash.png");
    arrowTexture_ = Novice::LoadTexture("./Resources/ya.png");
	pileTexture_ = Novice::LoadTexture("./Resources/effect.png");

	swordSe_ = Novice::LoadAudio("./Resources/Sounds/sword.mp3");
	bowSe_ = Novice::LoadAudio("./Resources/Sounds/bow.mp3");
	pileSe_ = Novice::LoadAudio("./Resources/Sounds/pile.mp3");
}
void Attack::Initialize() {
	weapon_ = WeaponType::Sword;
	prevWeapon_ = WeaponType::Sword;

	state_ = State::Idle;
	timer_ = 0;

	hasHit_ = false;

	for (int i = 0; i < kMaxArrows; i++) {
		arrows_[i] = {};
	}
}
void Attack::SetWeapon(WeaponType type)
{
	if (IsAttacking()) return; // 攻撃中は切り替え不可
	weapon_ = type;
}

void Attack::NextWeapon()
{
	if (IsAttacking()) return;
	// Jキーでは通常武器(Sword と Bow の2種類)のみを切り替える
	const int kNormalWeaponCount = 2;
	int next = ((int)weapon_ + 1) % kNormalWeaponCount;
	SetWeapon((WeaponType)next);
}

void Attack::Start()
{
	// 1. 待機状態からの1段目攻撃
	if (state_ == State::Idle) {
		state_ = State::Startup;
		timer_ = 0;
		hasHit_ = false;
		comboCount_ = (weapon_ == WeaponType::Sword) ? 1 : 0;
		return;
	}

	// 2. 剣のときのみ、後隙(Recovery)中の入力で3コンボ目まで派生
	if (weapon_ == WeaponType::Sword && state_ == State::Recovery && comboCount_ < kMaxCombo) {
		comboCount_++;
		state_ = State::Startup;
		timer_ = 0;
		hasHit_ = false; // 次のコンボでもう一度ヒット判定が出るようにリセット
	}
}

void Attack::StartSpecial()
{
	if (state_ != State::Idle) return;
	if (!CanUseSpecial()) return; // ゲージが溜まっていないと使えない
	pileGauge_ = 0;               // 使用したら0に戻して溜め直し
	prevWeapon_ = weapon_;
	weapon_ = WeaponType::PileBunker;
	state_ = State::Startup;
	timer_ = 0;
	hasHit_ = false;
}

void Attack::AddPileGauge(int amount)
{
	if (IsSpecialAttacking()) return;
	pileGauge_ += amount;
	if (pileGauge_ > kPileGaugeMax) pileGauge_ = kPileGaugeMax;
}

void Attack::SpawnArrows(const Vector2& playerPos, const Vector2& playerSize, float facing)
{
	const WeaponData& w = GetWeaponData();
	const float kArrowSpeed = 14.0f;
	const float kAnglesDeg[3] = { 0.0f, 20.0f, 40.0f };

	// 発射位置（プレイヤーの正面・中央の高さ）
	float x = (facing > 0.0f) ? playerPos.x + playerSize.x : playerPos.x - w.width;
	float y = playerPos.y + (playerSize.y + w.height);

	for (int angleIdx = 0; angleIdx < 3; angleIdx++) {
		for (int i = 0; i < kMaxArrows; i++) {
			if (!arrows_[i].isActive) {
				float rad = kAnglesDeg[angleIdx] * (kPi / 180.0f);

				arrows_[i].pos = { x, y };
				arrows_[i].vel = {
					cosf(rad) * kArrowSpeed * facing,
					sinf(rad) * kArrowSpeed
				};
				arrows_[i].size = { w.width, w.height };
				arrows_[i].damage = w.damage;
				arrows_[i].isActive = true;
				break;
			}
		}
	}
}


void Attack::Update(const Vector2& playerPos, const Vector2& playerSize, float facing)
{
	// 1. 発射済みの矢の移動・画面外消去処理
	for (int i = 0; i < kMaxArrows; i++) {
		if (!arrows_[i].isActive) continue;

		arrows_[i].pos.x += arrows_[i].vel.x;
		arrows_[i].pos.y += arrows_[i].vel.y;

		if (arrows_[i].pos.x < -100.0f || arrows_[i].pos.x > 1380.0f ||
			arrows_[i].pos.y < 0.0f || arrows_[i].pos.y > 900.0f) {
			arrows_[i].isActive = false;
		}
	}

	if (state_ == State::Idle) return;

	const WeaponData& w = GetWeaponData();
	timer_++;

	switch (state_) {
	case State::Startup:
		if (timer_ >= w.startupFrames) {
			state_ = State::Active;
			timer_ = 0;
			switch (weapon_) {
			case WeaponType::Sword:
				Novice::PlayAudio(swordSe_, false, 0.6f);
				break;
			case WeaponType::Bow:
				SpawnArrows(playerPos, playerSize, facing);
				Novice::PlayAudio(bowSe_, false, 0.6f);
				break;
			case WeaponType::PileBunker:
				Novice::PlayAudio(pileSe_, false, 0.8f);
				break;
			default:
				break;
			}

		}
		break;
	case State::Active:
		if (timer_ >= w.activeFrames) {
			state_ = State::Recovery;
			timer_ = 0;
		}
		break;
	case State::Recovery:
		if (timer_ >= w.recoveryFrames) {
			state_ = State::Idle;
			timer_ = 0;
			comboCount_ = 0; // コンボ終了でリセット
			// 必殺技が終わったら元の武器に戻す
			if (weapon_ == WeaponType::PileBunker) {
				weapon_ = prevWeapon_;
			}
		}
		break;
	default:
		break;
	}
}

void Attack::Draw(const Vector2& playerPos, const Vector2& playerSize, float facing, bool hideMelee) const
{
	if (IsHitboxActive() && !hideMelee)
	{
		Vector2 pos, size;
		GetHitbox(playerPos, playerSize, facing, pos, size);
		int x = (int)pos.x;
		int y = (int)pos.y * -1 + 800;
		bool flip = facing < 0.0f;

		if (weapon_ == WeaponType::Sword)
		{
			int idx = comboCount_ - 1;
			if (idx < 0)
			{
				idx = 0;
			}
			if (idx >= kMaxCombo)
			{
				idx = kMaxCombo - 1;
			}
			DrawTexture(swordTexture_, x, y, (int)size.x, (int)size.y, flip,
				idx * kSwordSize, 0, kSwordSize, kSwordSize);
		}
		else if (weapon_ == WeaponType::PileBunker)
		{
			DrawTexture(pileTexture_, x, y, (int)size.x, (int)size.y, flip,
				0, 0, kPileSrcW, kPileSrcH);
		}
	}

	for (int i = 0; i < kMaxArrows; i++)
	{
		if (!arrows_[i].isActive) continue;
		DrawArrowRotated(arrowTexture_, arrows_[i], kArrowSrcW, kArrowSrcH);
	}
}

bool Attack::IsAttacking() const { return state_ != State::Idle; }

bool Attack::IsSpecialAttacking() const
{
	return state_ != State::Idle && weapon_ == WeaponType::PileBunker;
}

bool Attack::IsHitboxActive() const
{
	// 剣と必殺技のときに近接当たり判定を有効にする
	return (weapon_ == WeaponType::Sword || weapon_ == WeaponType::PileBunker) && state_ == State::Active;
}

int Attack::GetDamage() const { return GetWeaponData().damage; }

const WeaponData& Attack::GetWeaponData() const
{
	return kWeapons[(int)weapon_];
}

void Attack::GetHitbox(const Vector2& playerPos, const Vector2& playerSize, float facing, Vector2& outPos, Vector2& outSize) const
{
	const WeaponData& w = GetWeaponData();

	outSize = { w.width, w.height };
	float x = (facing > 0.0f) ? playerPos.x + playerSize.x : playerPos.x - w.width;
	float y = playerPos.y + (playerSize.y + w.height * 2.0f) * 0.5f;
	outPos = { x, y };
}

void Attack::GetArrowHitboxes(const Arrow& a, Vector2 outPos[kArrowHitCount], Vector2& outSize)
{
	float len = sqrtf(a.vel.x * a.vel.x + a.vel.y * a.vel.y);
	Vector2 d = (len > 0.0f) ? Vector2{ a.vel.x / len, a.vel.y / len } : Vector2{ 1.0f, 0.0f };

	const float box = a.size.y;                   
	const float step = (a.size.x - box) * 0.5f;   
	// 矢の中心(ワールド座標、y上向き)
	Vector2 c = { a.pos.x + a.size.x * 0.5f, a.pos.y - a.size.y * 0.5f };

	for (int i = 0; i < kArrowHitCount; i++) {
		float offset = (i - 1) * step;
		float cx = c.x + d.x * offset;
		float cy = c.y + d.y * offset;
		outPos[i] = { cx - box * 0.5f, cy + box * 0.5f };
	}
	outSize = { box, box };
}
