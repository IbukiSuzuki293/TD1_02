#include "SceneManager.h"
#include <Novice.h>

//コンストラクタ
SceneManager::SceneManager() {
	//タイトル
	currentScene_ = Scene::Title;
	//次のシーン
	nextScene_ = Scene::Title;
	//フェードの状態
	fadeState_ = FadeState::None;
	//透明度
	fadeAlpha_ = 0;
	//フェードの速度
	fadeSpeed_ = 8;
}

void SceneManager::RequestChange(Scene nextScene) {
	if (fadeState_ != FadeState::None) {
		return;
	}
	if (currentScene_ == nextScene) {
		return;
	}
	nextScene_ = nextScene;
	//フェードする
	fadeState_ = FadeState::FadeOut;
}
void SceneManager::Update() {
	switch (fadeState_) {

	case FadeState::None:
		break;
	case FadeState::FadeOut:
		fadeAlpha_ += fadeSpeed_;
		if (fadeAlpha_ >= 255) {
			fadeAlpha_ = 255;
			currentScene_ = nextScene_;
			fadeState_ = FadeState::FadeIn;
		}
		break;
	case FadeState::FadeIn:
		fadeAlpha_ -= fadeSpeed_;
		if (fadeAlpha_ <= 0) {
			fadeAlpha_ = 0;
			fadeState_ = FadeState::None;
		}
		break;
	}
}
void SceneManager::DrawFade(int screenWidth, int screenHeight) {
	unsigned int color =
		static_cast<unsigned int>(fadeAlpha_);
	Novice::DrawBox(
		0, 0, screenWidth, screenHeight,
		0.0f, color, kFillModeSolid

	);
}
//シーン取得
Scene SceneManager::GetCurrentScene() const {
	return currentScene_;
}

bool SceneManager::IsFading() const {
	return fadeState_ != FadeState::None;
}
	