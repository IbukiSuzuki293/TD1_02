#include "Boss.h"
#include <cmath>
#include <cstdlib>
#include <math.h>
#include <random>

namespace {
    constexpr float kPlayerW = 64.0f;
    constexpr float kPlayerH = 64.0f;
    constexpr float kFloorY = 640.0f;
    constexpr float kBulletTexW = 128.0f;
    constexpr float kBulletTexH = 128.0f;
    constexpr int kBulletDamage = 3;
    constexpr int kDropDamage = 2;

    constexpr int kHeadDamageMultiplier = 2;

    Rect PartRect(const BodyPart& p) {
        return { p.world.x, p.world.y, p.world.x + p.width, p.world.y + p.height };
    }

}

//当たり判定用
bool CheckRectCollision(const Rect& a, const Rect& b) {
    return (a.left < b.right &&
            a.right > b.left &&
            a.top < b.bottom &&
            a.bottom > b.top);
}
void Boss::Initialize() {
    hp_ = kMaxHp;
    timer = 0.0f;
    currentMode = MODE::Idle;
    currentAttack = AttackMODE::NONE;
    //ダメージ
    hitDamage_ = 0;
    //移動関連
    t_ = 0.0f;
    t = 0.0f;
    isMoving_ = false;

    bullet_ = {};

    body.ResetPosition();
    head.ResetPosition();
    rightArm.ResetPosition();
    leftArm.ResetPosition();
    leftLeg.ResetPosition();
    rightLeg.ResetPosition();
    body.Update(0.0f);
}
Boss::Boss() {
    // 胴体を親として各パーツを接続
    body.AddChild(&head);
    body.AddChild(&rightArm);
    body.AddChild(&leftArm);
    body.AddChild(&leftLeg);
    body.AddChild(&rightLeg);

    body.SetTexture("./Resources/body.png", 275.0f, 190.0f);
    head.SetTexture("./Resources/hed.png", 130.0f, 80.0f);
    rightArm.SetTexture("./Resources/Arm1.png", 70.0f, 150.0f);
    leftArm.SetTexture("./Resources/Arm.png", 70.0f, 150.0f);
    leftLeg.SetTexture("./Resources/Leg.png", 127.0f, 60.0f);
    rightLeg.SetTexture("./Resources/Leg.png", 127.0f, 60.0f);
    bulletTexture_ = Novice::LoadTexture("./Resources/BossBullet.png");
    dropSe_ = Novice::LoadAudio("./Resources/Sounds/drop.mp3");
    shootSe_ = Novice::LoadAudio("./Resources/Sounds/bullet.mp3");
}

float Boss::CalcDistance(const Vector2& a, const Vector2& b) const {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return sqrtf(dx * dx + dy * dy);
}

Vector2 Boss::GetPosition() const{
    return Vector2{
        body.local.x + (body.width / 2),
        body.local.y + (body.height / 2)
    }; 
}

void Boss::ChangeState(MODE nextMode) {
    currentMode = nextMode;
    timer = 0.0f;
}

void Boss::SelectNextAttack(Vector2 playerPos) {
    float bossCenterX = body.world.x + (body.width * 0.5f);
    float playerCenterX = playerPos.x + kPlayerW * 0.5f;
    float distance = std::abs(playerCenterX - bossCenterX);

    if (distance > 400.0f) {
        // 遠ければ「近づく」か「遠距離攻撃」
        currentAttack = (rand() % 2 == 0) ? AttackMODE::APPROACH : AttackMODE::LONG;
        ChangeState(MODE::Telegraph);
    }
    else {
        DecideNextAttack(playerPos);
    }
}

//ボス当たり判定系
void Boss::ResolvePlayerCollision(Vector2& playerPos, float playerWidth, float playerHeight) {
    // 判定する全パーツを配列にまとめる
    const BodyPart* parts[] = { &body, &rightArm, &leftArm, &rightLeg, &leftLeg };

    for (const auto* part : parts) {
        
        Rect pRect = {
            playerPos.x,
            playerPos.y + playerHeight, // top
            playerPos.x + playerWidth,   // right
            playerPos.y   // bottom
        };
                
        Rect bRect = part->GetRect();
                
        if (!CheckRectCollision(pRect, bRect)) {
            continue;
        }

        float overlapLeft = pRect.right - bRect.left;   //左
        float overlapRight = bRect.right - pRect.left;   //右
        float overlapTop = bRect.top - pRect.bottom;   //上
        float overlapBottom = pRect.top - bRect.bottom;   //下
                
        float minOverlapX = (overlapLeft < overlapRight) ? overlapLeft : overlapRight;
        float minOverlapY = (overlapTop < overlapBottom) ? overlapTop : overlapBottom;
                
        if (minOverlapX < minOverlapY) {
            // 横方向の押し出し
            if (overlapLeft < overlapRight) {
                playerPos.x -= overlapLeft;  // 左へ押し出す
            }
            else {
                playerPos.x += overlapRight; // 右へ押し出す
            }
        }
        else {
            // 縦方向の押し出し
            if (overlapTop < overlapBottom) {
                playerPos.y += overlapTop;    // 上へ押し出す（パーツの上に乗る）
            }
            else {
                playerPos.y -= overlapBottom; // 下へ押し出す（ドッスンで下に押し出される）
            }
        }
    }
}



//技事の攻撃処理
//void Boss::UpdateAttack(float deltaTime, Vector2 playerPos) {
//    
//    Rect playerRect = {
//        playerPos.x,
//        playerPos.y,
//        playerPos.x + 64.0f,
//        playerPos.y + 64.0f
//    };
//
//    switch (currentAttack) {
//    case AttackMODE::SHORT:
//
//        break;
//    case AttackMODE::RightArmDrop: //右腕  
//        
//        break;
//    case AttackMODE::LeftArmDrop://左腕  
//     
//        break;
//    case AttackMODE::RightLegDrop: //右足  
//     
//        break;
//    case AttackMODE::LeftLegDrop:  //左足
// 
//        break;
//    case AttackMODE::LONG:  //遠距離攻撃
//        
//        break;
//    case AttackMODE::APPROACH: //近づく
// 
//        break;
//        // ...他の技
//    }
//}

//ボスのどのパーツを落とすか
void Boss::DecideNextAttack(Vector2 playerPos) {
    
    struct PartInfo {
        AttackMODE mode;
        float distX;
        float posY;
        float range; // 反応する横幅の広さ
    };

    float playerCenterX = playerPos.x + kPlayerW * 0.5f;

    PartInfo parts[] = {
        { AttackMODE::RightArmDrop, std::abs(playerCenterX - (rightArm.world.x + rightArm.width * 0.5f)), rightArm.world.y, 80.0f },
        { AttackMODE::LeftArmDrop,  std::abs(playerCenterX - (leftArm.world.x + leftArm.width * 0.5f)),  leftArm.world.y,  80.0f },
        { AttackMODE::RightLegDrop, std::abs(playerCenterX - (rightLeg.world.x + rightLeg.width * 0.5f)), rightLeg.world.y, 64.0f },
        { AttackMODE::LeftLegDrop,  std::abs(playerCenterX - (leftLeg.world.x + leftLeg.width * 0.5f)),  leftLeg.world.y,  64.0f }
    };
    
    AttackMODE bestAttack = AttackMODE::LONG;
    float minDistance = FLT_MAX;

    for (const auto& part : parts) {
        // 「パーツの真下にいる」かつ「範囲内」かつ「今まで調べたパーツより近い」場合
        if (playerPos.y > part.posY && part.distX < part.range && part.distX < minDistance) {
            minDistance = part.distX;
            bestAttack = part.mode;
        }
    }

    currentAttack = bestAttack;
    ChangeState(MODE::Telegraph);
}

void Boss::UpdateTegraph() {

    float shakeAmplitude = 6.0f;
    float shakeFrequency = 60.0f;
    switch (currentAttack) {
    case AttackMODE::RightArmDrop: //右腕
        rightArm.UpdateShake(timer, shakeAmplitude, shakeFrequency);
        break;
    case AttackMODE::LeftArmDrop:  //左腕
        leftArm.UpdateShake(timer, shakeAmplitude, shakeFrequency);
        break;
    case AttackMODE::RightLegDrop: //右足
        rightLeg.UpdateShake(timer, shakeAmplitude, shakeFrequency);
        break;
    case AttackMODE::LeftLegDrop:  //左足
        leftLeg.UpdateShake(timer, shakeAmplitude, shakeFrequency);
        break;
    case AttackMODE::LONG:  //遠距離攻撃
        head.UpdateShake(timer, 4.0f, 40.0f);
        break;
    case AttackMODE::APPROACH: //近づく
        
        break;
    }
}

//攻撃する時一回だけ呼び出す
void Boss::OnEnterAttack(Vector2 playerPos) {
    dropLanded_ = false;
    rightArm.ResetPosition();
    leftArm.ResetPosition();
    rightLeg.ResetPosition();
    leftLeg.ResetPosition();
    head.ResetPosition();

    switch (currentAttack) {
    case AttackMODE::RightArmDrop: //右腕
        rightArm.StartMove(rightArm.local.x, kFloorY - body.world.y - rightArm.height, 60.0f, Easing::InBack);
        break;
    case AttackMODE::LeftArmDrop:  //左腕
        leftArm.StartMove(leftArm.local.x, kFloorY - body.world.y - leftArm.height, 60.0f, Easing::InBack);
        break;
    case AttackMODE::RightLegDrop: //右足
        rightLeg.StartMove(rightLeg.local.x, kFloorY - body.world.y - rightLeg.height, 60.0f, Easing::InBack);
        break;
    case AttackMODE::LeftLegDrop:  //左足
        leftLeg.StartMove(leftLeg.local.x, kFloorY - body.world.y - leftLeg.height, 60.0f, Easing::InBack);
        break;
    case AttackMODE::LONG:  //遠距離攻撃
        ShootBullet(playerPos);
        break;
    case AttackMODE::APPROACH: //近づく
        body.StartMove(playerPos.x, body.local.y, 60.0f, Easing::OutQuad);
        break;
    }
}

//位置を戻すとき用
void Boss::OnExitAttack() {
    switch (currentAttack) {
    case AttackMODE::SHORT:
        // 近接攻撃の移動や判定処理

        break;
    case AttackMODE::RightArmDrop: //右腕
        rightArm.StartReturnMove(60.0f, Easing::OutQuad);
        break;
    case AttackMODE::LeftArmDrop://左腕
        leftArm.StartReturnMove(60.0f, Easing::OutQuad);
        break;
    case AttackMODE::RightLegDrop: //右足
        rightLeg.StartReturnMove(60.0f, Easing::OutQuad);
        break;
    case AttackMODE::LeftLegDrop:  //左足
        leftLeg.StartReturnMove(60.0f, Easing::OutQuad);
        break;
    case AttackMODE::LONG:  //遠距離攻撃

        break;
    case AttackMODE::APPROACH: //近づく
        // プレイヤーに向かって移動する処理

        break;
        // ...他の技
    }
}

//デフォルト右往左往
//第二　攻撃回数追加

#pragma region ボスの遠距離
///   弾    ///
//弾を飛ばす関数
void Boss::ShootBullet(Vector2 targetPos) {
    // すでに弾が飛んでいるなら何もしない
    if (bullet_.isActive) return;

    bullet_.isActive = true;
    Novice::PlayAudio(shootSe_, false, 0.7f);
    bullet_.width = 128.0f;
    bullet_.height = 128.0f;

    // 発射位置（ボスの中心座標から弾の半分のサイズを引いて中央に合わせる）
    bullet_.pos.x = body.world.x + (body.width * 0.5f) - (bullet_.width * 0.5f);
    bullet_.pos.y = body.world.y + (body.height * 0.5f) - (bullet_.height * 0.5f);

    // ボスからプレイヤーへの方向ベクトルを計算
    float bulletCx = bullet_.pos.x + bullet_.width * 0.5f;
    float bulletCy = bullet_.pos.y + bullet_.height * 0.5f;
    float dx = (targetPos.x + kPlayerW * 0.5f) - bulletCx;
    float dy = (targetPos.y + kPlayerH * 0.5f) - bulletCy;
    float length = std::hypot(dx, dy);

    float bulletSpeed = 350.0f; // 重めの弾なので少しゆっくり

    if (length > 0.0f) {
        bullet_.velocity.x = (dx / length) * bulletSpeed;
        bullet_.velocity.y = (dy / length) * bulletSpeed;
    }
    else {
        bullet_.velocity = { -bulletSpeed, 0.0f };
    }
}

//弾とプレイヤーの矩形当たり判定
bool Boss::UpdateBullet(float deltaTime, Vector2 playerPos, float playerWidth, float playerHeight) {
    if (!bullet_.isActive) return false;

    bullet_.pos.x += bullet_.velocity.x * deltaTime;
    bullet_.pos.y += bullet_.velocity.y * deltaTime;

    Rect bulletRect = {
        bullet_.pos.x,
        bullet_.pos.y,
        bullet_.pos.x + bullet_.width,
        bullet_.pos.y + bullet_.height
    };

    Rect playerRect = {
        playerPos.x,
        playerPos.y,
        playerPos.x + playerWidth,
        playerPos.y + playerHeight
    };

    if (CheckRectCollision(bulletRect, playerRect)) {
        bullet_.isActive = false;  // 当たったら消す
        return true;
    }

    if (bullet_.pos.x < -100.0f || bullet_.pos.x > 1380.0f ||
        bullet_.pos.y < -100.0f || bullet_.pos.y > 820.0f) {
        bullet_.isActive = false;
    }
    return false;
}
#pragma endregion

const BodyPart* Boss::GetCurrentDropPart() const {
    switch (currentAttack) {
    case AttackMODE::RightArmDrop: return &rightArm;
    case AttackMODE::LeftArmDrop:  return &leftArm;
    case AttackMODE::RightLegDrop: return &rightLeg;
    case AttackMODE::LeftLegDrop:  return &leftLeg;
    default: return nullptr;
    }
}

bool Boss::CheckPartHit(const Rect& playerRect) const {
    if (currentMode != MODE::Attack) return false;

    const BodyPart* part = nullptr;
    switch (currentAttack) {
    case AttackMODE::RightArmDrop: part = &rightArm; break;
    case AttackMODE::LeftArmDrop:  part = &leftArm;  break;
    case AttackMODE::RightLegDrop: part = &rightLeg; break;
    case AttackMODE::LeftLegDrop:  part = &leftLeg;  break;
    default: return false;
    }

    if (!part->IsMoving()) return false;  // 着地後は当たり判定なし
    return CheckRectCollision(part->GetBottomAttackRect(), playerRect);
}

//ボスの動き
void Boss::Update(const Vector2& playerPos, float deltaTime) {
    timer += deltaTime;
    hitDamage_ = 0;
    Vector2 bossCenter = GetPosition();
    float bossCenterX = body.local.x + body.width / 2.0f;
    if (playerPos.x < bossCenterX) {
        head.flipx = false;
    }
    else {
        head.flipx = true;
    }
    //float distance = CalcDistance(bossCenter, playerPos);
    //float diseX = std::abs(bossCenter.x - playerPos.x);
    //float diseY = std::abs(bossCenter.y - playerPos.y);
    
    switch (currentMode) {
        case MODE::Idle:  //待機
            if (timer >= 1.0f) {
                SelectNextAttack(playerPos);
            }      
            break;
        case MODE::Telegraph:  //予備動作
            UpdateTegraph();
            if (timer >= attackTable[currentAttack].telegraphTime) {
                OnEnterAttack(playerPos);
                ChangeState(MODE::Attack);
            }
            break;
        case MODE::Attack:   //攻撃
            //UpdateAttack();
            if (timer >= attackTable[currentAttack].attackTime) {
                OnExitAttack();
                ChangeState(MODE::Colldown);
            }
            break;
        case MODE::Colldown: //硬直
            if (timer >= attackTable[currentAttack].cooldownTime) {
                currentAttack = AttackMODE::NONE;
                ChangeState(MODE::Idle);
            }
            break;
    }

    if (damageFlashTimer_ > 0.0f) {
        damageFlashTimer_ -= deltaTime;
        if (damageFlashTimer_ < 0.0f) {
            damageFlashTimer_ = 0.0f;
        }
    }

    body.UpdateMove();
    head.UpdateMove();
    rightArm.UpdateMove();
    leftArm.UpdateMove();
    rightLeg.UpdateMove();
    leftLeg.UpdateMove();
    if (currentMode == MODE::Attack && !dropLanded_) {
        const BodyPart* part = GetCurrentDropPart();
        if (part && !part->IsMoving()) {
            Novice::PlayAudio(dropSe_, false, 1.5f);
            dropLanded_ = true;
        }
    }

    bool bulletHit = UpdateBullet(deltaTime, playerPos, 64.0f, 64.0f);
    //全パーツの位置更新
    body.Update(deltaTime);
    //ResolvePlayerCollision(playerPos, 64.0f, 64.0f);

    Rect playerRect = { playerPos.x, playerPos.y,
                        playerPos.x + kPlayerW, playerPos.y + kPlayerH };
    if (bulletHit) {
        hitDamage_ = kBulletDamage;
    }
    if (CheckPartHit(playerRect) && hitDamage_ < kDropDamage) {
        hitDamage_ = kDropDamage;
    }

    
}

//ボスの上乗るよう
int Boss::GetPlatforms(Rect* out, int maxCount) const {
    const BodyPart* parts[] = { &body, &rightArm, &leftArm };
    int n = 0;
    for (const BodyPart* p : parts) {
        if (n >= maxCount) break;
        out[n++] = { p->world.x, p->world.y,
                     p->world.x + p->width, p->world.y + p->height };
    }
    return n;
}

bool Boss::TakeHit(const Rect& attackRect, int damage, bool* outHitHead) {
    if (outHitHead) *outHitHead = false;
    if (hp_ <= 0) return false;

    if (CheckRectCollision(attackRect, PartRect(head))) {
        if (outHitHead) *outHitHead = true;
        hp_ -= damage * kHeadDamageMultiplier;
        if (hp_ < 0) hp_ = 0;
        //ダメージを受けて白くなったaaaa
        damageFlashTimer_ = 0.15f;
        return true;
    }

    const BodyPart* parts[] = { &rightArm, &leftArm, &rightLeg, &leftLeg, &body };
    for (const BodyPart* p : parts) {
        if (CheckRectCollision(attackRect, PartRect(*p))) {
            hp_ -= damage;
            if (hp_ < 0) hp_ = 0;
            //ダメージを受けて白くなった
            damageFlashTimer_ = 0.15f;
            return true;
        }
    }
    return false;
}

void Boss::DrawBullet() {
    if (!bullet_.isActive) return;

    if (bulletTexture_ >= 0) {
        Novice::DrawSprite(
            static_cast<int>(bullet_.pos.x),
            static_cast<int>(bullet_.pos.y),
            bulletTexture_,
            bullet_.width / kBulletTexW, bullet_.height / kBulletTexH,
            0.0f, WHITE
        );
    }
}

void Boss::Draw() {
    unsigned int color = 0xFFFFFFFF;

    if (damageFlashTimer_ > 0.0f) {
        color = 0xFFFFFF80;
    }

    //head.Draw(color);
    //rightArm.Draw(color);
    //leftArm.Draw(color);
    //rightLeg.Draw(color);
    //leftLeg.Draw(color);
    body.Draw(color);
    DrawBullet();
}
