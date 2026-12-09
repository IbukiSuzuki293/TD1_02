#pragma once
#include <Novice.h>
#include <vector>
#include <string>
#include <math.h>
#include <cmath>
#include "Vector2.h"

namespace Easing {
	inline float InQuad(float t) {
		return t * t;
	}
	inline float OutQuad(float t) {
		return t * (2.0f - t);
	}
	inline float InBack(float t) {
		const float c1 = 1.70158f;
		const float c2 = c1 + 1.0f;
		return c2 * t * t * t - c1 * t * t;
	}
}

using EaseFunc = float(*)(float);

struct Rect {
	float left;
	float top;
	float right;
	float bottom;
};

class BodyPart {
public:
	

	//親からの相対座標角度
	Vector2 local = {};
	Vector2 world = {};
	Vector2 base = {};

	float width = 0.0f;
	float height = 0.0f;
	bool isAttacking = false;

	int textureHandle = -1;
	float texW = 0.0f;   // 元画像の幅
	float texH = 0.0f;   // 元画像の高さ

	BodyPart* parent = nullptr;
	std::vector<BodyPart*> minipart;

	BodyPart(float x, float y, float w, float h);
	void SetTexture(const char* path, float imgW, float imgH);
	void AddChild(BodyPart* mini);
	void Update(float deltaTime);
	void Draw(unsigned int color = 0xFFFFFFFF);

	void StartMove(float targetX, float targetY, float durationFrame = 120.0f, EaseFunc easeFunc = Easing::OutQuad);
	// 元の初期位置(base)に戻る用
	void StartReturnMove(float durationFrame = 120.0f, EaseFunc easeFunc = Easing::OutQuad);
	// 毎フレーム呼ぶイージング関数
	void UpdateMove();
	
	// 移動中かどうか確認する用
	bool IsMoving() const { return isMoving_; }

	Rect GetBottomAttackRect() const;

	//予備動作用
	void UpdateShake(float timer, float amplitude = 6.0f, float frequency = 50.0f);
	void ResetPosition();

	//ボスとプレイヤーの接触判定用
	Rect GetRect()const {
		return {
			world.x,
			world.y,
			world.x + width,
			world.y + height
		};
	}

	//顔の反転用
	bool flipx = false;
private:
	float t_ = 0.0f;
	float speed_ = 1.0f / 120.0f;
	bool isMoving_ = false;
	Vector2 startPos_ = {};
	Vector2 endPos_ = {};

	//void UpdateEasingMove(EaseFunc easeFunc);

	EaseFunc currentEase_ = Easing::OutQuad;
};
