#include "Player.h"

namespace
{
	struct AnimData
	{
		int row;
		int frameCount;
		int interval;
		bool loop;
		const int* frameTimes;
	};

	const int kPileFrameTimes[4] = { 10, 10, 20, 40 };
	const int kArrowFrameTimes[2] = { 10, 14 };

	const AnimData kAnims[] =
	{
		//stand
		{0, 4, 15, true, nullptr},
		//walk
		{1, 4, 15, true, nullptr},
		//dodge
		{2, 1, 60, true, nullptr},
		//up
		{3, 1, 15, false, nullptr},
		//down
		{4, 1, 15, true, nullptr},
		//sword
		{5, 4, 15, true, nullptr},
		//bow
		{6, 4, 15, false, kArrowFrameTimes},
		//pile
		{7, 4, 40, false, kPileFrameTimes},
	};
}
Player::Player() : pos_{ 640.0f, kGroundY_ }
{
	textureHandleStand_ = Novice::LoadTexture("./Resources/stand.png");
	textureHandleRun_ = Novice::LoadTexture("./Resources/run.png");
	textureHandleDodge_ = Novice::LoadTexture("./Resources/dodge.png");
	textureHandleUp_ = Novice::LoadTexture("./Resources/up.png");
	textureHandleDown_ = Novice::LoadTexture("./Resources/down.png");
	textureHandleSword_ = Novice::LoadTexture("./Resources/attack.png");
	textureHandleBow_ = Novice::LoadTexture("./Resources/arrow.png");
	textureHandlePile_ = Novice::LoadTexture("./Resources/urth.png");

	dodgeSe_ = Novice::LoadAudio("./Resources/Sounds/dodge.mp3");
}
void Player::Initialize() {
	pos_ = { 640.0f,kGroundY_ };

	//HP
	hp_ = kMaxHp;
	//回避
	isDodging_ = false;
	dodgeTimer_ = 0;
	dodgeCooldown_ = 0;
	dodgeDir_ = 1.0f;
	//攻撃
	isAttacking_ = false;
	isRecovery_ = false;
	weaponType_ = WeaponType::Sword;
	//アニメーション
	animaState_ = AnimaState::stand;
	animTimer_ = 0;
	animFrame_ = 0;
	isMoving_ = false;
	//その他
	comboCount_ = 0;
	invincibleTimer_ = 0;
	moveInputX_ = 0.0f;

	ridingId_ = -1;
	ridingPrevLeft_ = 0.0f;
	isGrounded_ = false;
	velocityY_ = 0.0f;
}

void Player::Move(const Vector2& delta)
{
	moveInputX_ += delta.x;
	pos_.x += delta.x;
	pos_.y += delta.y;
	if (delta.x != 0.0f)
	{
		isMoving_ = true;
	}
}

void Player::Jump()
{
	if (isGrounded_) {
		velocityY_ = 18.0f;
		isGrounded_ = false;
	}
}

void Player::Dodge(float facing)
{
	if (isDodging_ || dodgeCooldown_ > 0)
	{
		return;
	}

	isDodging_ = true;
	dodgeTimer_ = 0;
	dodgeDir_ = (facing >= 0.0f) ? 1.0f : -1.0f;
	Novice::PlayAudio(dodgeSe_, false, 0.6f);

	if (velocityY_ > 0.0f) {
		velocityY_ = 0.0f;
	}
}

void Player::SetAttackingMotion(bool isAttacking, WeaponType weaponType, bool isRecovery)
{
	isAttacking_ = isAttacking;
	weaponType_ = weaponType;
	isRecovery_ = isRecovery;
}

void Player::Update(MapChip& mapChip)
{
	if (invincibleTimer_ > 0) {
		invincibleTimer_--;
	}

	// クールタイムのカウントダウン
	if (dodgeCooldown_ > 0) {
		dodgeCooldown_--;
	}

	//壁の当たり判定
	float moveX = moveInputX_;
	moveInputX_ = 0.0f;

	if (isDodging_) {
		const int kDodgeDuration = 10;
		const float kDodgeDistance = size_.x * 3.0f;
		const float kDodgeSpeed =
			kDodgeDistance / kDodgeDuration;

		moveX = dodgeDir_ * kDodgeSpeed;

		dodgeTimer_++;
		if (dodgeTimer_ >= kDodgeDuration) {
			isDodging_ = false;
			dodgeCooldown_ = 15;
		}
	}
	//移動先のx座標
	float nextX = pos_.x + moveX;
	//プレイヤーの上下端
	int screenTop = static_cast<int>(704.0f - pos_.y);
	int screenBottom = screenTop + static_cast<int>(size_.y);
	//右に移動するとき
	if (moveX > 0.0f) {
		int chipX = static_cast<int>((nextX + size_.x - 1) / 64.0f);
		int chipY1 = screenTop / 64;
		int chipY2 = (screenBottom - 1) / 64;

		if (mapChip.IsSolid(chipX, chipY1) ||
			mapChip.IsSolid(chipX, chipY2)) {
			//壁の左側で止める
			nextX = chipX * 64.0f - size_.x;
		}
	}
	//左に移動するとき
	if (moveX < 0.0f) {
		int chipX = static_cast<int>(nextX / 64.0f);
		int chipY1 = screenTop / 64;
		int chipY2 = (screenBottom - 1) / 64;

		if (mapChip.IsSolid(chipX, chipY1) ||
			mapChip.IsSolid(chipX, chipY2)) {
			nextX = (chipX + 1) * 64.0f;
		}
	}
	//判定結果を反映
	pos_.x = nextX;
	//Y方向の移動・当たり判定
	if (!isGrounded_ && !isDodging_) {
		const float kGravity = 0.8f;
		velocityY_ -= kGravity;
		//落下後のプレイヤーの位置
		float nextY = pos_.y + velocityY_;
		//移動先の画面上の上下端
		int nextTop =
			static_cast<int>(704.0f - nextY);
		int nextBottom =
			nextTop + static_cast<int>(size_.y);
		int chipX1 = static_cast<int>(pos_.x / 64.0f);
		int chipX2 = static_cast<int>((pos_.x + size_.x - 1) / 64.0f);
		//下に落ちるとき
		if (velocityY_ < 0.0f) {
			//次に接触するマップチップブロックの行番号
			int chipY = (nextBottom - 1) / 64;
			if (mapChip.IsSolid(chipX1, chipY) ||
				mapChip.IsSolid(chipX2, chipY)) {
				//床の上で止める
				nextY = 704.0f + size_.y - chipY * 64.0f;
				velocityY_ = 0.0f;
				isGrounded_ = true;
			}
		}
		//上にジャンプするとき
		else if (velocityY_ > 0.0f) {
			int chipY = nextTop / 64;
			if (mapChip.IsSolid(chipX1, chipY) ||
				mapChip.IsSolid(chipX2, chipY)) {
				nextY = 704.0f - (chipY + 1) * 64.0f;
				velocityY_ = 0.0f;
			}
		}
		//判定後の座標を反映
		pos_.y = nextY;
	}


}

void Player::AnimUpdate()
{

	AnimaState next = AnimaState::stand;
	if (isAttacking_)
	{
		switch (weaponType_)
		{
		case WeaponType::Sword: next = AnimaState::sword; break;
		case WeaponType::Bow: next = AnimaState::bow; break;
		case WeaponType::PileBunker: next = AnimaState::pile; break;
		}
	}
	else if (velocityY_ > 0.0f)
	{
		next = AnimaState::up;
	}
	else if (velocityY_ < 0.0f)
	{
		next = AnimaState::down;
	}
	else if (isMoving_)
	{
		next = AnimaState::walk;
	}
	else if (isDodging_)
	{
		next = AnimaState::dodge;
	}

	if (next != animaState_)
	{
		animaState_ = next;
		animTimer_ = 0;
		animFrame_ = 0;
	}
	else
	{
		const AnimData& anim = kAnims[(int)animaState_];
		animTimer_++;

		int duration = anim.frameTimes ? anim.frameTimes[animFrame_] : anim.interval;

		if (animTimer_ >= duration)
		{
			animTimer_ = 0;
			if (anim.loop)
				animFrame_ = (animFrame_ + 1) % anim.frameCount;
			else if (animFrame_ < anim.frameCount - 1)
				animFrame_++;
		}
	}
	isMoving_ = false;
}

void Player::LandOnPlatforms(const Rect* platforms, int count)
{
	
	const float kLandTolerance = 20.0f;

	if (ridingId_ >= 0) {
		bool stillRiding = false;
		if (ridingId_ < count && isGrounded_) {
			const Rect& r = platforms[ridingId_];
			pos_.x += r.left - ridingPrevLeft_;
			if (pos_.x + size_.x > r.left && pos_.x < r.right) {
				pos_.y = 704.0f + size_.y - r.top;
				ridingPrevLeft_ = r.left;
				stillRiding = true;
			}
		}
		if (stillRiding) return;
		ridingId_ = -1;
		isGrounded_ = false;
	}

	// ② 落下中だけ着地判定(下からは通り抜けられる)
	if (isGrounded_ || velocityY_ >= 0.0f) return;

	float feetNow = 704.0f - pos_.y + size_.y;  // 足元のスクリーンY
	float feetPrev = feetNow + velocityY_;      // 前フレームの足元

	for (int i = 0; i < count; i++) {
		const Rect& r = platforms[i];
		if (pos_.x + size_.x <= r.left || pos_.x >= r.right) continue;

		// 前フレームは上面より上にいて、今フレームで上面に届いた
		if (feetNow >= r.top && feetPrev <= r.top + kLandTolerance) {
			pos_.y = 704.0f + size_.y - r.top;
			velocityY_ = 0.0f;
			isGrounded_ = true;
			ridingId_ = i;
			ridingPrevLeft_ = r.left;
			return;
		}
	}
}

void Player::Draw(float facing, int combo) const
{
	if (IsBlinkHidden()) {
		return;
	}

	int left = (int)pos_.x;
	int top = (int)pos_.y * -1 + 704;
	int right = left + (int)size_.x;
	int bottom = top + (int)size_.y;

	int x1 = left;
	int x2 = right;
	if (facing < 0.0f)
	{
		x1 = right; x2 = left;
	}

	const AnimData& anim = kAnims[(int)animaState_];


	// 左から64ずつ切り取る位置
	int srcX = animFrame_ * kSrcWidth_;
	int srcY = anim.row * kSrcHeight_;

	int idx = 0;
	int texture = textureHandleStand_;
	switch (animaState_)
	{
	case AnimaState::sword:
		texture = textureHandleSword_;
		idx = combo - 1;
		if (idx < 0)
		{
			idx = 0;
		}
		if (idx >= kMaxCombo)
		{
			idx = kMaxCombo - 1;
		}
		// コンボ1段につき2枚(攻撃中、後隙)
		srcX = (idx * 2 + (isRecovery_ ? 1 : 0)) * kSrcWidth_;
		break;
	case AnimaState::bow: texture = textureHandleBow_; break;
	case AnimaState::pile: texture = textureHandlePile_; break;
	case AnimaState::walk: texture = textureHandleRun_; break;
	case AnimaState::dodge: texture = textureHandleDodge_; break;
	case AnimaState::up: texture = textureHandleUp_; break;
	case AnimaState::down: texture = textureHandleDown_; break;
	default:
		break;
	}


	Novice::DrawQuad(
		x1, top,       // 左上
		x2, top,      // 右上
		x1, bottom,    // 左下
		x2, bottom,   // 右下
		srcX, srcY,      // 画像の切り取り開始位置
		kSrcWidth_, kSrcHeight_, // 切り取る幅・高さ
		texture,
		WHITE
	);
}
