#include "ShotManager.h"
#include "../ImageManager.h"

ShotManager::ShotManager(int maxNum) :
	shots_(maxNum),		// maxNum 個作っておく
	handle_(-1),
	angleOffset_(0.0),
	shineHandle_(-1)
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
		shot.Update();
	}
}

void ShotManager::Draw()
{
	bool isOrb = (handle_ != -1 && shineHandle_ != -1);	// 丸い弾の絵がそろっているか
	for (auto& shot : shots_)
	{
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
	handle_ = ImageManager::GetInstance().Load(bodyPath);
	shineHandle_ = ImageManager::GetInstance().Load(shinePath);
	angleOffset_ = 0.0;	// 回さない
}

void ShotManager::SetImage(const std::wstring& path, double angleOffset)
{
	handle_ = ImageManager::GetInstance().Load(path);	// 失敗なら -1
	angleOffset_ = angleOffset;
}

bool ShotManager::FireAngle(float centerX, float centerY, float angle, float speed, unsigned int color)
{
	Shot* shot = FindFreeShot();
	if (shot == nullptr) return false;	// 空きなし

	// 真ん中 → 左上にずらす
	float half = shot->GetSize() / 2.0f;
	shot->FireAngle(centerX - half, centerY - half, angle, speed, color);
	return true;
}

bool ShotManager::FireTo(float centerX, float centerY, float targetCenterX, float targetCenterY, float speed, unsigned int color, bool isRead)
{
	Shot* shot = FindFreeShot();
	if (shot == nullptr) return false;	// 空きなし

	float half = shot->GetSize() / 2.0f;
	shot->FireTo(centerX - half, centerY - half,
		targetCenterX - half, targetCenterY - half, speed, color);
	shot->SetRead(isRead);
	return true;
}

ShotManager::Shots_t& ShotManager::GetShots()
{
	return shots_;
}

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
			return &shot;
		}
	}
	return nullptr;
}
