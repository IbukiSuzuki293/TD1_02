#pragma once
#include "MapChip.h"
#include "player.h"

//ステージの種類の管理
enum class StageType {
	Titole,//タイトル
	Tutorial,//チュートリアル
	Boss,//ボス
	Clear,
	Over
};
class Stage{

public:
	//初期化
	void Initialize();

	//ステージの切り替え
	void ChangeStage(StageType type);

	//プレイヤーの更新
	void Update(Player& player);
	//描画
	void Draw();

private:
	//マップチップ
	MapChip mapChip;

	//現在のステージ
	//注意書きがあったので初期値を宣言しています↓
	StageType currentStage = StageType::Titole;
	//新規追加
	int backGround = -1;
};

