# VS Code のビルドタスク（tasks.json）から呼ばれるスクリプト
# このPCに入っている Visual Studio（Community でも Insiders でも）の MSBuild を自動で探してビルドする
param([string]$Configuration = "Debug")

# vswhere：入っている Visual Studio の場所を教えてくれる、Microsoft のツール
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"

# C++ が使える、一番新しい Visual Studio の MSBuild を探す（-prerelease で Insiders 版も探す）
$msbuild = & $vswhere -latest -prerelease -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -find "MSBuild\Current\Bin\MSBuild.exe" | Select-Object -First 1

if (-not $msbuild) {
	Write-Host "error: MSBuild が見つかりません。Visual Studio の「C++ によるデスクトップ開発」を入れてください"
	exit 1
}

# プロジェクトは、このスクリプトの1つ上のフォルダにある
& $msbuild "$PSScriptRoot\..\DxLibTemplate4.vcxproj" "-p:Configuration=$Configuration" "-p:Platform=x64" -nologo -v:minimal -m
exit $LASTEXITCODE
