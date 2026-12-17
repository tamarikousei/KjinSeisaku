#include <DxLib.h>
#include "Application.h"

// 中身は Application に任せる
int WINAPI WinMain(_In_ HINSTANCE, _In_opt_ HINSTANCE, _In_ LPSTR, _In_ int)
{
	auto& app = Application::GetInstance();

	if (!app.Init())
	{
		return -1;
	}
	app.Run();
	app.Terminate();
	return 0;
}
