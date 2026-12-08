#pragma once
enum class Scene {
	Title,
	Tutorial,
	Boss,
	GameOver,
	GameClear
};
class SceneManager
{
public:
	//コンストラクタ
	SceneManager();

	//シーン変更
	void RequestChange(Scene nextScene);

	void Update();

	void DrawFade(int screenWidth, int screenHeight);

	Scene GetCurrentScene()const;

	bool IsFading() const;
private:
	enum class FadeState {
		None,
		FadeOut,
		FadeIn
	};

	Scene currentScene_;

	Scene nextScene_;

	FadeState fadeState_;

	int fadeAlpha_;

	int fadeSpeed_;
};

