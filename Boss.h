#pragma once
#include <math.h>
#include <map>
#include "Vector2.h"
#include "BodyPart.h"
#include "Player.h"

struct BossBullet {
    Vector2 pos = {};      // 弾の左上座標
    Vector2 velocity = {}; // 1秒あたりの移動速度
    float width = 128.0f;
    float height = 128.0f;
    bool isActive = false; // 画面に存在しているか
};

//パーツが追従か独自か
enum class PARTMODE {
    Follow,
    unique
};

//攻撃の流れ
enum class MODE {
    Idle,      //待機
    Telegraph, //予備動作
    Attack,    //攻撃
    Colldown   //硬直
};

//攻撃の種類
enum class AttackMODE {
    NONE,
    SHORT,     //近接
    MEGASHORT, //強近接
    RightArmDrop, //右腕
    LeftArmDrop,  //左腕
    RightLegDrop, //右足
    LeftLegDrop,  //左足
    LONG,      //遠距離
    APPROACH   //近づく

};

struct AttackData {
    float telegraphTime; // 予備動作の時間
    float attackTime;    // 攻撃の時間
    float cooldownTime;  // 硬直の時間
};

struct Bullet {
    float x, y;
    float vx, vy;
    bool isActive = false;
};

class Boss
{
private:
   
    float CalcDistance(const Vector2& a, const Vector2& b) const;
    Vector2 GetPosition() const;
    
    float t = 0.0f;
    float t_ = 0.0f;
    bool isMoving_ = false;
    
    float timer = 0.0f;
    AttackMODE currentAttack = AttackMODE::NONE;
    MODE currentMode = MODE::Idle;

    std::map<AttackMODE, AttackData> attackTable = {
        { AttackMODE::SHORT,        { 0.5f, 0.3f, 0.0f } },
        { AttackMODE::MEGASHORT,    { 1.2f, 0.5f, 0.0f } },
        { AttackMODE::RightArmDrop, { 0.5f, 3.0f, 0.0f } },
        { AttackMODE::LeftArmDrop,  { 0.5f, 3.0f, 0.0f } },
        { AttackMODE::RightLegDrop, { 0.5f, 1.5f, 0.0f } },
        { AttackMODE::LeftLegDrop,  { 0.5f, 1.5f, 0.0f } },
        { AttackMODE::LONG,         { 1.0f, 1.5f, 0.0f } },
        { AttackMODE::APPROACH,     { 0.0f, 1.0f, 0.0f } },
    };

    void ChangeState(MODE nextMode);
    void SelectNextAttack(Vector2 playerPos);
    void UpdateAttack(float deltaTime, Vector2 playerPos);

    //遠距離系の関数
    BossBullet bullet_;
    int bulletTexture_ = -1;

    void ShootBullet(Vector2 targetPos);
    bool UpdateBullet(float deltaTime, Vector2 playerPos, float playerWidth, float playerHeight);
    bool CheckPartHit(const Rect& playerRect) const;
    int hitDamage_ = 0;
    static constexpr int kMaxHp = 5000;//Hp管理用
    int hp_ = kMaxHp;
    void DrawBullet();

    //当たり判定系統
    int damageTimer = 0;
    float damageFlashTimer_ = 0.0f;

public:
    //プレイヤーハート８
    
    BodyPart body{ 800.0f, 150.0f, 276.0f, 190.0f };
    BodyPart head{ 75.0f, -100.0f, 130.0f, 80.0f };
    BodyPart rightArm{ 295.0f, 0.0f, 70.0f, 150.0f }; // 胴体の右
    BodyPart leftArm{ -90.0f, 0.0f, 70.0f, 150.0f }; // 胴体の左
    BodyPart leftLeg{ -7.0f, 220.0f, 128.0f, 60.0f }; // 胴体の左
    BodyPart rightLeg{ 157.0f, 220.0f, 128.0f, 60.0f }; // 胴体の右

    
    Boss();
    //予備動作用関数
    void UpdateTegraph();
    void Initialize();
    void OnEnterAttack(Vector2 playerPos);
    void OnExitAttack();
    void Update(const Vector2& player, float deltaTime);
    void Draw();

    int GetPlatforms(Rect* out, int maxCount) const;
    //近接でどこのパーツ落とすか？
    void DecideNextAttack(Vector2 playerPos);

    ///   当たり判定   ///
    int GetHitDamage() const { return hitDamage_; }
    //プレイヤーとボスは当たっているぞ
    void ResolvePlayerCollision(Vector2& playerPos, float playerWidth, float playerHeight);
    //bool CheckBodyCollision(const Rect& playerRect);
    //void CheckPlayerAttack(const Rect& playerAttackRect);
    //ボスに攻撃が当たったら
    

    int GetHp() const { return hp_; }
    int GetMaxHp() const { return kMaxHp; }
    bool IsDead() const { return hp_ <= 0; }

    //イージング変数リセット用
    void startMove();

    bool TakeHit(const Rect& attackRect, int damage, bool* outHitHead = nullptr);
    

    const BodyPart* GetCurrentDropPart() const;
    int dropSe_ = -1;
    int shootSe_ = -1;
    bool dropLanded_ = false;

    //ボス遠距離発射
    //void shootAtBoss(Vector2 playerPos, Vector2 headPos);

};

//腕が下まで落ち切らない
//遠距離発動する距離がおかしい

//ボスが画面外に突っ込まない
//ボスに乗っている時のアクションを調整
