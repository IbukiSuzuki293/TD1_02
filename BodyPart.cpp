#include "BodyPart.h"
#include <vector>
#include <string>
#include <cmath>
#include "Vector2.h"

//胴体 300  200
//左右腕　70 150
//左右足　150 70
//頭　130 80

BodyPart::BodyPart(float lx, float ly, float w, float h) {
	local.x = lx;
	local.y = ly;
    local.angle = 0.0f;

    base.x = lx;
    base.y = ly;
    base.angle = 0.0f;

    width = w;
    height = h;
    isAttacking = false;
}

void BodyPart::AddChild(BodyPart* mini) {
	mini->parent = this;
	minipart.push_back(mini);
}

void BodyPart::Update(float deltaTime) {
    if (parent != nullptr) {
        
        float cosA = cosf(parent->world.angle);
        float sinA = sinf(parent->world.angle);

        world.x = parent->world.x + (local.x * cosA - local.y * sinA);
        world.y = parent->world.y + (local.x * sinA + local.y * cosA);
        world.angle = parent->world.angle + local.angle;
    }
    else {

        world = local;
    }

    
    for (BodyPart* child : minipart) {
        child->Update(deltaTime);
    }
}

void BodyPart::SetTexture(const char* path, float imgW, float imgH) {
	textureHandle = Novice::LoadTexture(path);
	texW = imgW;
	texH = imgH;
}
void BodyPart::Draw(unsigned int color) {
	if (textureHandle >= 0) {
        float scaleX = width / texW;
        float drawX = world.x;
        if (flipx) {
            scaleX *= -1.0f;
            drawX += width;
        }
		// 表示サイズ(width/height)に合わせて拡縮
		Novice::DrawSprite(
			static_cast<int>(drawX),
			static_cast<int>(world.y),
			textureHandle,
			scaleX, height / texH,
			world.angle, color
		);
	}
	else {
		// 画像未設定のときは従来どおり箱を表示
		Novice::DrawBox(
			static_cast<int>(world.x), static_cast<int>(world.y),
			static_cast<int>(width), static_cast<int>(height),
			world.angle, color, kFillModeSolid
		);
	}
	for (BodyPart* child : minipart) {
		child->Draw(color);
	}
}

/// 移動イージング用　///
//パーツを動かすときに呼ぶよう　※bodyパーツは動かすと全てのパーツもついてくる
void BodyPart::StartMove(float targetX, float targetY, float durationFrame, EaseFunc easeFunc) {
    startPos_ = local;
    endPos_.x = targetX;
    endPos_.y = targetY;
    t_ = 0.0f;
    speed_ = (durationFrame > 0.0f) ? (1.0f / durationFrame) : 1.0f;
    currentEase_ = easeFunc;
    isMoving_ = true;
}
//元に戻す用
void BodyPart::StartReturnMove(float durationFrame, EaseFunc easeFunc) {
    StartMove(base.x, base.y, durationFrame, easeFunc);
}


void BodyPart::UpdateMove() {
    if (!isMoving_) return;

    t_ += speed_;
    if (t_ >= 1.0f) {
        t_ = 1.0f;
        isMoving_ = false;
    }

    float easedT = currentEase_(t_);
    local.x = startPos_.x + (endPos_.x - startPos_.x) * easedT;
    local.y = startPos_.y + (endPos_.y - startPos_.y) * easedT;
}

Rect BodyPart::GetBottomAttackRect() const {
    float attackHeight = 20.0f; // 下から何ピクセル分を攻撃判定にするか

    Rect rect;
    rect.left = world.x;
    rect.right = world.x + width;
    rect.bottom = world.y + height;
    rect.top = rect.bottom - attackHeight; // 一番下から attackHeight 分だけ上

    return rect;
}

//予備動作用
void BodyPart::UpdateShake(float timer, float amplitude, float frequency) {
    float offsetX = sinf(timer * frequency) * amplitude;
    local.x = base.x + offsetX;
    local.y = base.y;
}

void BodyPart::ResetPosition() {
    local.x = base.x;
    local.y = base.y;

    isMoving_ = false;
    t_ = 0.0f;
    startPos_ = base;
    endPos_ = base;
}


