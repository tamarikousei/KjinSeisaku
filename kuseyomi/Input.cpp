#include "Input.h"
#include<DxLib.h>

namespace {
    // キーコンフィグファイルの先頭
    struct KeyConfigHeader {
        char signature[4];// "kcfg"（ファイルの見分け用）
        float version=1.0f;
        int dataNum=0;// データ数
    };

    constexpr float kDeadZone = 0.25f;          // スティックの遊び（25%）
    constexpr float kTriggerOn = 0.5f;          // RT を半分以上で「撃つ」
    constexpr float kXInputStickMax = 32767.0f;
    constexpr float kXInputTriggerMax = 255.0f;
    constexpr float kDInputStickMax = 1000.0f;  // XInput でないパッド
}

Input::Input() :
    leftStick_(),
    rightStick_(),
    rightTrigger_(0.0f),
    device_(InputDevice::keyboardMouse),
    lastMouseX_(0),
    lastMouseY_(0)
{
    GetMousePoint(&lastMouseX_, &lastMouseY_);
    ResetInputSetting();

    editableList_ = { "ok","back","pause","shot" };
    Load();

    // 全部のキーを false で用意しておく（「キーがない」を防ぐ）
    for (const auto& row : inputTable_) {
        currentInput_[row.first] = false;
        lastInput_[row.first] = false;
    }

}

void Input::ResetInputSetting()
{
    // 決定
    inputTable_["ok"] = {
        { PeripheralType::keybd,KEY_INPUT_RETURN },
        { PeripheralType::keybd,KEY_INPUT_SPACE },
        { PeripheralType::pad,PAD_INPUT_A },// A
        { PeripheralType::mouse,MOUSE_INPUT_LEFT },
    };
    // 戻る
    inputTable_["back"] = {
        { PeripheralType::keybd,KEY_INPUT_BACK },
        { PeripheralType::pad,PAD_INPUT_B },// B
        { PeripheralType::mouse,MOUSE_INPUT_RIGHT },
    };
    // ポーズ
    inputTable_["pause"] = {
        { PeripheralType::keybd,KEY_INPUT_P },
        { PeripheralType::keybd,KEY_INPUT_TAB },
        { PeripheralType::pad,PAD_INPUT_R },// START
    };
    // 撃つ
    inputTable_["shot"] = {
        { PeripheralType::mouse,MOUSE_INPUT_LEFT },
        { PeripheralType::pad,PAD_INPUT_Z },// RB
    };
    inputTable_["dash"] = {
        { PeripheralType::keybd,KEY_INPUT_LSHIFT },
        { PeripheralType::pad,PAD_INPUT_Y },// LB
    };
    inputTable_["up"] = {
        { PeripheralType::keybd,KEY_INPUT_UP },
        { PeripheralType::keybd,KEY_INPUT_W },
        { PeripheralType::pad,PAD_INPUT_UP },
    };
    inputTable_["down"] = {
        { PeripheralType::keybd,KEY_INPUT_DOWN },
        { PeripheralType::keybd,KEY_INPUT_S },
        { PeripheralType::pad,PAD_INPUT_DOWN },
    };

    inputTable_["left"] = {
        { PeripheralType::keybd,KEY_INPUT_LEFT },
        { PeripheralType::keybd,KEY_INPUT_A },
        { PeripheralType::pad,PAD_INPUT_LEFT },
    };
    inputTable_["right"] = {
        { PeripheralType::keybd,KEY_INPUT_RIGHT },
        { PeripheralType::keybd,KEY_INPUT_D },
        { PeripheralType::pad,PAD_INPUT_RIGHT },
    };
}

bool Input::IsPressed(const std::string& code) const
{
    if(!currentInput_.contains(code)){
        return false;
    }
    return currentInput_.at(code);
}

bool Input::IsTriggered(const std::string& code) const
{
    // const なので [] は使えず at を使う（ないキーは先に弾く）
    if (!currentInput_.contains(code)) {
        return false;
    }
    return currentInput_.at(code) &&
            !lastInput_.at(code);// 押した瞬間
}

void Input::Update()
{
    lastInput_ = currentInput_;	// 前のフレームとして残す

    // 生の入力
    std::array<char, 256> keyState;
    GetHitKeyStateAll(keyState.data());
    auto padNum = GetJoypadNum();
    auto padState = 0;
    if (padNum > 0) {
        padState = GetJoypadInputState(DX_INPUT_PAD1);
    }
    auto mouseState = GetMouseInput();

    // キー名ごとに、割り当てたどれかが押されていれば true
    for (const auto& row : inputTable_) {
        for (const auto& inputInfo : row.second) {
            switch (inputInfo.type) {
            case PeripheralType::keybd:
                currentInput_[row.first] = keyState[inputInfo.id];
                break;
            // パッド・マウスはビットフラグなので & で調べる
            case PeripheralType::pad:
                currentInput_[row.first] = (padState & inputInfo.id);
                break;
            case PeripheralType::mouse:
                currentInput_[row.first] = (mouseState & inputInfo.id);
                break;

            }
            if (currentInput_[row.first]) {// 1つ押されていれば終わり
                break;
            }
        }
    }

    // ---- スティックと RT ----
    UpdateAnalog();

    // RT は量なので、ここで "shot" に足す
    if (rightTrigger_ >= kTriggerOn) {
        currentInput_["shot"] = true;
    }

    // ---- キーマウ／パッドの自動切り替え（最後にさわったほう） ----
    bool padTouched = (padState != 0) ||
        (leftStick_.SqLength() > 0.0f) || (rightStick_.SqLength() > 0.0f) ||
        (rightTrigger_ >= kTriggerOn);

    bool keyTouched = (mouseState != 0);
    for (char k : keyState) {
        if (k != 0) { keyTouched = true; break; }
    }
    int mouseX = 0, mouseY = 0;
    GetMousePoint(&mouseX, &mouseY);
    if (mouseX != lastMouseX_ || mouseY != lastMouseY_) {   // マウスが動いた
        keyTouched = true;
    }
    lastMouseX_ = mouseX;
    lastMouseY_ = mouseY;

    if (padTouched) device_ = InputDevice::pad;
    if (keyTouched) device_ = InputDevice::keyboardMouse;  // 同時ならキーマウ
}

void Input::UpdateAnalog()
{
    leftStick_ = Vec2();    // パッドが抜けたときのため 0 に戻す
    rightStick_ = Vec2();
    rightTrigger_ = 0.0f;

    if (GetJoypadNum() <= 0) return;

    // XInput（Xbox 系）
    XINPUT_STATE xs;
    if (GetJoypadXInputState(DX_INPUT_PAD1, &xs) == 0) {   // 0 で成功
        // 上が + なので y を反転
        leftStick_ = ApplyDeadZone(xs.ThumbLX / kXInputStickMax, -xs.ThumbLY / kXInputStickMax);
        rightStick_ = ApplyDeadZone(xs.ThumbRX / kXInputStickMax, -xs.ThumbRY / kXInputStickMax);
        rightTrigger_ = xs.RightTrigger / kXInputTriggerMax;
        return;
    }

    // DirectInput（下が +、RT なし）
    int lx = 0, ly = 0, rx = 0, ry = 0;
    GetJoypadAnalogInput(&lx, &ly, DX_INPUT_PAD1);
    GetJoypadAnalogInputRight(&rx, &ry, DX_INPUT_PAD1);
    leftStick_ = ApplyDeadZone(lx / kDInputStickMax, ly / kDInputStickMax);
    rightStick_ = ApplyDeadZone(rx / kDInputStickMax, ry / kDInputStickMax);
}

Vec2 Input::ApplyDeadZone(float x, float y)
{
    Vec2 v(x, y);
    float len = v.Length();

    // 遊びの中は 0
    if (len < kDeadZone) {
        return Vec2();
    }
    if (len > 1.0f) {
        len = 1.0f;
    }

    // 25%〜100% を 0〜1 に広げ直す
    float rate = (len - kDeadZone) / (1.0f - kDeadZone);
    v.Normalize();
    v.x *= rate;
    v.y *= rate;
    return v;
}

void Input::Save()
{
    FILE* fp = nullptr;
    fopen_s(&fp, "keyconf.kcfg", "wb");// バイナリで書く
    if (fp == nullptr) {
        return;
    }
    // ヘッダ
    KeyConfigHeader header;

    //memcpy(&header.signature, "kcfg", 4);
    header.signature[0] = 'k';
    header.signature[1] = 'c';
    header.signature[2] = 'f';
    header.signature[3] = 'g';
    header.version = 1.0f;
    header.dataNum = static_cast<int>(inputTable_.size());
    fwrite(&header, sizeof(header), 1, fp);

    // 1行ずつ：名前の長さ → 名前 → 実入力の数 → 実入力
    for (const auto& tableRow : inputTable_) {
        uint8_t codeNameSize = static_cast<uint8_t>(tableRow.first.size());
        fwrite(&codeNameSize, sizeof(codeNameSize), 1, fp);
        fwrite(tableRow.first.data(), sizeof(char) * tableRow.first.size(), 1, fp);
        uint8_t inputInfoNum = static_cast<uint8_t>(tableRow.second.size());
        fwrite(&inputInfoNum, sizeof(inputInfoNum), 1, fp);
        //fwrite(tableRow.second.data(), sizeof(InputInfo)*tableRow.second.size(),1, fp);
        fwrite(tableRow.second.data(), sizeof(InputInfo),tableRow.second.size(), fp);
    }
    fclose(fp);	// 必ず閉じる

}

void Input::Load()
{
    int handle = FileRead_open(L"keyconf.kcfg");
    // 初回はファイルがないので無視
    if (handle < 0) {
        return;
    }
    KeyConfigHeader header;
    FileRead_read(&header, sizeof(header), handle);

    for (int i = 0;i < header.dataNum;++i) {
        uint8_t nameSize = 0;
        FileRead_read(&nameSize, sizeof(nameSize), handle);
        std::string name;
        name.resize(nameSize);
        FileRead_read(name.data(), sizeof(char) * nameSize, handle);
        if (!inputTable_.contains(name)) {
            // TODO：飛ばすときは FileRead_seek で読み進める
            continue;
        }
        uint8_t infoNum;
        FileRead_read(&infoNum, sizeof(infoNum), handle);
        std::vector<InputInfo> inputInfoes;
        inputInfoes.resize(infoNum);
        FileRead_read(inputInfoes.data(), static_cast<int>(sizeof(InputInfo) * inputInfoes.size()), handle);
        inputTable_[name] = inputInfoes;
    }

    FileRead_close(handle);
}
