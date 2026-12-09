#include <Novice.h>
#include "Player.h"
#include "Boss.h"
#include "Stage.h"
#include "Attack.h"
#include "Ui.h"
#include "SceneManager.h"
#include "dummy.h"
const char kWindowTitle[] = "1224_転装";

const float kAttackScreenBase = 800.0f;

void UpdatePlayerAndAttack(Player& player, Attack& attack, Stage& stage, WeaponUI& weaponUI,
	float& facing, const char* keys, const char* preKeys)
{
	bool isSpecialStunned = attack.IsSpecialAttacking();
	bool isAttacking = attack.IsAttacking();

	if (!player.IsDodging() && !isSpecialStunned)
	{
		if (keys[DIK_A] && keys[DIK_D]) {}
		else if (keys[DIK_A]) { player.Move(Vector2{ -5.0f, 0.0f }); facing = -1.0f; }
		else if (keys[DIK_D]) { player.Move(Vector2{ 5.0f, 0.0f }); facing = 1.0f; }
	}

	if (!preKeys[DIK_K] && keys[DIK_K] && !isSpecialStunned && !isAttacking) {
		player.Dodge(facing);
	}
	if (!player.IsDodging() && !isSpecialStunned && !isAttacking && !preKeys[DIK_W] && keys[DIK_W]) {
		player.Jump();
	}
	player.SetAttackingMotion(attack.IsAttacking(), attack.GetWeapon(), attack.IsRecovery());
	stage.Update(player);
	player.AnimUpdate();

	if (!preKeys[DIK_J] && keys[DIK_J]) attack.NextWeapon();
	weaponUI.Update(attack.GetWeapon());

	if (!player.IsDodging() && !preKeys[DIK_SPACE] && keys[DIK_SPACE]) attack.Start();
	if (!player.IsDodging() && !preKeys[DIK_L] && keys[DIK_L]) attack.StartSpecial();

	attack.Update(player.GetPos(), player.GetSize(), facing);
}

void CheckAttackHitDummy(Attack& attack, const Player& player, Dummy& dummy, float facing)
{
	if (attack.IsHitboxActive() && !attack.HasHit())
	{
		Vector2 hbPos, hbSize;
		attack.GetHitbox(player.GetPos(), player.GetSize(), facing, hbPos, hbSize);
		if (dummy.IsHit(hbPos.x, kAttackScreenBase - hbPos.y, hbSize.x, hbSize.y))
		{
			dummy.TakeHit(attack.GetDamage());
			attack.MarkHit();
			attack.AddPileGauge(1);
		}
	}

	Arrow* arrows = attack.GetArrows();
	for (int i = 0; i < Attack::kMaxArrows; i++)
	{
		if (!arrows[i].isActive) continue;

		Vector2 hbPos[Attack::kArrowHitCount], hbSize;
		Attack::GetArrowHitboxes(arrows[i], hbPos, hbSize);
		for (int k = 0; k < Attack::kArrowHitCount; k++)
		{
			if (dummy.IsHit(hbPos[k].x, kAttackScreenBase - hbPos[k].y, hbSize.x, hbSize.y))
			{
				dummy.TakeHit(arrows[i].damage);
				arrows[i].isActive = false;
				attack.AddPileGauge(1);
				break;
			}
		}
	}

}

Rect MakeAttackRect(const Vector2& pos, const Vector2& size)
{
	float top = kAttackScreenBase - pos.y;
	return { pos.x, top, pos.x + size.x, top + size.y };
}

void CheckAttackHitBoss(Attack& attack, const Player& player, Boss& boss, float facing)
{
	if (attack.IsHitboxActive() && !attack.HasHit())
	{
		Vector2 hbPos, hbSize;
		attack.GetHitbox(player.GetPos(), player.GetSize(), facing, hbPos, hbSize);
		bool hitHead = false;
		if (boss.TakeHit(MakeAttackRect(hbPos, hbSize), attack.GetDamage(), &hitHead))
		{
			attack.MarkHit();
			if (hitHead) attack.AddPileGauge(1);
		}
	}

	Arrow* arrows = attack.GetArrows();
	for (int i = 0; i < Attack::kMaxArrows; i++)
	{
		if (!arrows[i].isActive) continue;

		Vector2 hbPos[Attack::kArrowHitCount], hbSize;
		Attack::GetArrowHitboxes(arrows[i], hbPos, hbSize);
		for (int k = 0; k < Attack::kArrowHitCount; k++)
		{
			bool hitHead = false;
			if (boss.TakeHit(MakeAttackRect(hbPos[k], hbSize), arrows[i].damage, &hitHead))
			{
				arrows[i].isActive = false;
				if (hitHead) attack.AddPileGauge(1);
				break;
			}
		}
	}
}

// Windowsアプリでのエントリーポイント(main関数)
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int) {

	// ライブラリの初期化
	Novice::Initialize(kWindowTitle, 1280, 704);
	//シーン切り替えで使用する
	//ライブラリのサイズを変えたらここも変えてね☆
	const int kWindowWidth = 1280;
	const int kWindowHeight = 704;
	// キー入力結果を受け取る箱
	char keys[256] = { 0 };
	char preKeys[256] = { 0 };

	Player player;
	//ステージ生成
	Stage stage;

	//ステージ初期化
	stage.Initialize();

	Attack attack;
	float facing = 1.0f;

	Boss boss;
	float bosTimer = 0.02f;

	WeaponUI weaponUI;

	PileUI pileUi;

	Hp hpUi;
	Dummy dummy;

	SceneManager sceneManager;

	

	Scene previousScene = sceneManager.GetCurrentScene();
	int titleBgmHandle = Novice::LoadAudio("./Resources/Sounds/title.mp3");
	int tutorialBgmHandle = Novice::LoadAudio("./Resources/Sounds/tutorial.mp3");
	int bossBgmHandle = Novice::LoadAudio("./Resources/Sounds/boss.mp3");
	int gameOverBgmHandle = Novice::LoadAudio("./Resources/Sounds/gameOver.mp3");
	int clearBgmHandle = Novice::LoadAudio("./Resources/Sounds/clear.mp3");

	int bgmVoiceHandle = Novice::PlayAudio(titleBgmHandle, true, 0.5f);
	Scene prevScene = sceneManager.GetCurrentScene();
	// ウィンドウの×ボタンが押されるまでループ
	while (Novice::ProcessMessage() == 0) {
		// フレームの開始
		Novice::BeginFrame();


		// キー入力を受け取る
		memcpy(preKeys, keys, 256);
		Novice::GetHitKeyStateAll(keys);

		///
		/// ↓更新処理ここから
		///
		
		//ボスの倍速　この数値を増やすとボスが機敏になります
		
		///	
		//ステージの描画

		if (!sceneManager.IsFading()) {
			switch (sceneManager.GetCurrentScene()) {
				//タイトルシーン
			case Scene::Title:
				if (Novice::CheckHitKey(DIK_SPACE)) {
					sceneManager.RequestChange(Scene::Tutorial);
					player.Initialize();
					attack.Initialize();
				}
				break;
				//チュートリアル
			case Scene::Tutorial:
				if (!preKeys[DIK_RETURN] && keys[DIK_RETURN]) {
					sceneManager.RequestChange(Scene::Boss);
					
				}
				
				UpdatePlayerAndAttack(player, attack, stage, weaponUI, facing, keys, preKeys);
				CheckAttackHitDummy(attack, player, dummy, facing);
				dummy.Update();
				break;
				//ボス戦
			case Scene::Boss: {
				Vector2 playerScreenPos = player.GetScreenPos();
				boss.Update(playerScreenPos, bosTimer);
				//Vector2 pPos = player.GetPos();
				//boss.ResolvePlayerCollision(pPos, 64.0f, 64.0f);

				int bossDamage = boss.GetHitDamage();
				if (bossDamage > 0) {
					player.TakeDamage(bossDamage);
				}

				UpdatePlayerAndAttack(player, attack, stage, weaponUI, facing, keys, preKeys);

				// ボスの胴体・腕に乗る
				Rect platforms[3];
				int platformCount = boss.GetPlatforms(platforms, 3);
				player.LandOnPlatforms(platforms, platformCount);

				CheckAttackHitBoss(attack, player, boss, facing);

				if (boss.IsDead()) {
					sceneManager.RequestChange(Scene::GameClear);
				}
				if (player.IsDead()) {
					sceneManager.RequestChange(Scene::GameOver);
				}
				break;
			}
							//ゲームオーバー
			case Scene::GameOver:
				if (Novice::CheckHitKey(DIK_SPACE)) {
					sceneManager.RequestChange(Scene::Title);
				}
				break;
				//ゲームクリア
			case Scene::GameClear:
				if (Novice::CheckHitKey(DIK_SPACE)) {
					sceneManager.RequestChange(Scene::Title);
				}
				break;
			}
		}
		sceneManager.Update();
		if (previousScene != sceneManager.GetCurrentScene()) {
			player.ReleasePlatform();
			attack.ResetPileGauge();
			previousScene = sceneManager.GetCurrentScene();
			switch (previousScene) {
			case Scene::Title:
				stage.ChangeStage(StageType::Titole);
				break;
			case Scene::Tutorial:
				stage.ChangeStage(StageType::Tutorial);
				player.Initialize();
				boss.Initialize();
				attack.Initialize();
				facing = 1.0f;
				bosTimer = 0.02f;
				
				break;
			case Scene::Boss:
				stage.ChangeStage(StageType::Boss);
				player.Initialize();
				boss.Initialize();
				attack.Initialize();
				facing = 1.0f;
				bosTimer = 0.02f;
				break;
			case Scene::GameClear:
				stage.ChangeStage(StageType::Clear);
				break;
			case Scene::GameOver:
				stage.ChangeStage(StageType::Over);
				break;
			default:
				break;
			}
		}

		//bgm
		Scene nowScene = sceneManager.GetCurrentScene();
		if (nowScene != prevScene) {
			if (bgmVoiceHandle != -1) {
				Novice::StopAudio(bgmVoiceHandle);
				bgmVoiceHandle = -1;
			}
			switch (nowScene) {
				//タイトルbgm
			case Scene::Title:
				bgmVoiceHandle = Novice::PlayAudio(titleBgmHandle, true, 0.5f);
				break;
				//チュートリアルbgm
			case Scene::Tutorial:
				bgmVoiceHandle = Novice::PlayAudio(tutorialBgmHandle, true, 0.5f);
				break;
				//ボスbgm
			case Scene::Boss:
				bgmVoiceHandle = Novice::PlayAudio(bossBgmHandle, true, 0.5f);
				break;
			case Scene::GameOver:
				bgmVoiceHandle = Novice::PlayAudio(gameOverBgmHandle, true, 0.5f);
				break;
			case Scene::GameClear:
				bgmVoiceHandle = Novice::PlayAudio(clearBgmHandle, true, 0.5f);
				break;
			default:
				break;
			}
			prevScene = nowScene;

		}

		///  ボス  ///
		// 1. 挙動
		

		

		///
		/// ↑更新処理ここまで
		///

		///
		/// ↓描画処理ここから
		///
		
		switch (sceneManager.GetCurrentScene()) {
		case Scene::Title:
			//タイトルの描画
			stage.Draw();
			break;
		case Scene::Tutorial:
			//タイトルの描画
			stage.Draw();
			dummy.Draw();
			player.Draw(facing, attack.GetComboCount());
			attack.Draw(player.GetPos(), player.GetSize(), facing, player.IsBlinkHidden());
			weaponUI.Draw();
			pileUi.Draw(attack.GetPileGauge(), Attack::kPileGaugeMax);
			hpUi.Draw(player.GetHp(), player.GetMaxHp());
			break;
		case Scene::Boss:
			stage.Draw();
			boss.Draw();

			//ステージの描画
			player.Draw(facing, attack.GetComboCount());
			attack.Draw(player.GetPos(), player.GetSize(), facing, player.IsBlinkHidden());


			weaponUI.Draw();
			pileUi.Draw(attack.GetPileGauge(), Attack::kPileGaugeMax);
			hpUi.Draw(player.GetHp(), player.GetMaxHp());
			break;
		case Scene::GameOver:
			//ゲームオーバーの描画
			stage.Draw();
			break;
		case Scene::GameClear:
			//ゲームクリアの描画
			stage.Draw();
			break;
		}

		sceneManager.DrawFade(kWindowWidth, kWindowHeight);

		///
		/// ↑描画処理ここまで
		///

		// フレームの終了
		Novice::EndFrame();

		// ESCキーが押されたらループを抜ける
		if (preKeys[DIK_ESCAPE] == 0 && keys[DIK_ESCAPE] != 0) {
			break;
		}
	}

	// ライブラリの終了
	Novice::Finalize();
	return 0;
}
