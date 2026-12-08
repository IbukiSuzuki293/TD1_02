#include "Stage.h"
#include<Novice.h>
void Stage::Initialize() {
	//マップチップの初期化
	mapChip.Initialize();

	//最初はチュートリアルを表示
	ChangeStage(StageType::Titole);
}

void Stage::ChangeStage(StageType type) {
	currentStage = type;
	switch (currentStage) {
	case StageType::Titole:
		mapChip.SetBackground(BackgroundType::Titole);
		break;
	case StageType::Tutorial:

		//チュートリアル用のCSVを読み込み
		mapChip.LoadMap(
			"./Resources/Maps/Tutorial.csv"
		);
		//チュートリアル用背景
		mapChip.SetBackground(BackgroundType::Tutorial);
		break;
	case StageType::Boss:
		//ボス戦用のステージCSVを読み込み
		mapChip.LoadMap(
			"./Resources/Maps/Boss.csv"
		);
		mapChip.SetBackground(BackgroundType::Boss);
		break;
	case StageType::Clear:
		mapChip.SetBackground(BackgroundType::Clear);
		break;
	case StageType::Over:
		mapChip.SetBackground(BackgroundType::Over);
		break;
	}
}
void Stage::Update(Player& player) {
	player.Update(mapChip);
}
void Stage::Draw() {
	bool drawMap = false;
	if (currentStage == StageType::Tutorial ||
		currentStage == StageType::Boss) {
		drawMap = true;
	}
	//マップの描画をします
	mapChip.Draw(drawMap);
}
