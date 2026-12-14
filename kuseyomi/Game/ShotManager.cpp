#include "ShotManager.h"
#include "../ImageManager.h"

// shots_(maxNum) … vector を maxNum 個の Shot で作る（Shot のコンストラクタが maxNum 回呼ばれる）
ShotManager::ShotManager(int maxNum) :
	shots_(maxNum),
	handle_(-1),		// SetImage が呼ばれるまでは絵なし（四角）
	angleOffset_(0.0),
	shineHandle_(-1)	// SetOrbImage が呼ばれるまでは、ふつうの弾
{
}

void ShotManager::Init()
{
	for (auto& shot : shots_)
	{
		shot.Init();
	}
}

void ShotManager::Update()
{
	for (auto& shot : shots_)
	{
		shot.Update();	// 使っていない弾は Shot::Update の中ですぐ return する
	}
}

void ShotManager::Draw()
{
	// 丸い弾の絵がそろっていれば丸い弾、そうでなければふつうの弾（どちらかが読めなかったら、ふつうの弾で描く）
	bool isOrb = (handle_ != -1 && shineHandle_ != -1);
	for (auto& shot : shots_)
	{
		// 使っていない弾は、どちらの関数の中でもすぐ return する
		if (isOrb)
		{
			shot.DrawOrb(handle_, shineHandle_);
		}
		else
		{
			shot.Draw(handle_, angleOffset_);
		}
	}
}

void ShotManager::SetOrbImage(const std::wstring& bodyPath, const std::wstring& shinePath)
{
	handle_ = ImageManager::GetInstance().Load(bodyPath);	// 体はふつうの弾と同じ箱に入れる
	shineHandle_ = ImageManager::GetInstance().Load(shinePath);
	angleOffset_ = 0.0;	// 回さないので使わない
}

void ShotManager::SetImage(const std::wstring& path, double angleOffset)
{
	// 読み込みは ImageManager にまかせる（失敗したら -1 が返ってきて、四角で描かれる）
	handle_ = ImageManager::GetInstance().Load(path);
	angleOffset_ = angleOffset;
}

bool ShotManager::FireAngle(float centerX, float centerY, float angle, float speed, unsigned int color)
{
	Shot* shot = FindFreeShot();
	if (shot == nullptr) return false;	// 全部使用中なので撃てない

	// 弾は「左上の位置」で動くので、真ん中から大きさの半分だけ左上にずらす
	float half = shot->GetSize() / 2.0f;
	shot->FireAngle(centerX - half, centerY - half, angle, speed, color);
	return true;
}

bool ShotManager::FireTo(float centerX, float centerY, float targetCenterX, float targetCenterY, float speed, unsigned int color)
{
	Shot* shot = FindFreeShot();
	if (shot == nullptr) return false;	// 全部使用中なので撃てない

	// 出す位置も狙う位置も、同じだけ左上にずらす（向きは変わらない）
	float half = shot->GetSize() / 2.0f;
	shot->FireTo(centerX - half, centerY - half,
		targetCenterX - half, targetCenterY - half, speed, color);
	return true;
}

ShotManager::Shots_t& ShotManager::GetShots()
{
	return shots_;
}

// 読むだけ版（const の関数から呼ばれたときは、こちらが自動で選ばれる）
const ShotManager::Shots_t& ShotManager::GetShots() const
{
	return shots_;
}

Shot* ShotManager::FindFreeShot()
{
	for (auto& shot : shots_)
	{
		if (!shot.IsExist())
		{
			return &shot;	// 使っていない弾を見つけたら、その場所（アドレス）を返す
		}
	}
	return nullptr;	// 全部使用中
}
