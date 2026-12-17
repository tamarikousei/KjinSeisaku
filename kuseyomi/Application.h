#pragma once
#include "Geometry.h"

// アプリ全体（起動・メインループ・終了）。1つだけ（Singleton）
class Application
{
private:
	bool requestExit_;
	Size wsize_;				// ウィンドウの大きさ

	Application();	// 外で作らせない
	Application(const Application&) = delete;	// コピー禁止

public:
	static Application& GetInstance();

	~Application() {}

	bool Init();
	void Run();
	void Terminate();

	const Size& GetWindowSize() const;

	void RequestExit();
};
