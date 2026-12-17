#pragma once
#include<array>
#include<string>
#include<map>
#include<vector>
#include "Vec2.h"

// 今使っている入力機器
enum class InputDevice {
	keyboardMouse,
	pad
};

// 周辺機器の種類
enum class PeripheralType {
	keybd,
	pad,
	mouse
};

// 実入力
struct InputInfo {
	PeripheralType type;
	int id;
};

class KeyconfigScene;
// 入力まとめ
class Input
{
	friend KeyconfigScene;
private:
	std::vector<std::string> editableList_;// キーコンフィグで変えられるもの
	using InputTable_t = std::map < std::string, std::vector<InputInfo>>;
	InputTable_t inputTable_;// キー名 → 実入力
	InputTable_t tmpInputTable_;// キーコンフィグ用

	using InputState_t = std::map<std::string, bool>;// キー名 → 押しているか
	InputState_t currentInput_;// 今
	InputState_t lastInput_;// 前のフレーム

	// ---- アナログ ----
	Vec2 leftStick_;		// 0〜1（右が+x、下が+y）
	Vec2 rightStick_;
	float rightTrigger_;	// 0〜1（XInput のみ）

	// ---- 自動切り替え ----
	InputDevice device_;	// 最後にさわった機器
	int lastMouseX_;		// 前のマウス位置
	int lastMouseY_;

	void ResetInputSetting();	// 割り当てを初期化
	void UpdateAnalog();	// スティックと RT を読む
	static Vec2 ApplyDeadZone(float x, float y);	// 遊びを 0 にして 0〜1 に広げ直す
public:
	Input();

	bool IsPressed(const std::string& code)const;	// 押している
	bool IsTriggered(const std::string& code)const;	// 押した瞬間

	void Update();

	Vec2 GetLeftStick() const { return leftStick_; }	// 移動用
	Vec2 GetRightStick() const { return rightStick_; }	// 照準用

	bool IsUsingPad() const { return device_ == InputDevice::pad; }

	void Save();	// キーコンフィグを保存
	void Load();	// キーコンフィグを読む

};

