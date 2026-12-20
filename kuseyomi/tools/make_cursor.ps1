# 照準（マウスカーソルの代わり）のドット絵を作るスクリプト（Alien Takeover と同じ4色に合わせる）
# 使い方: powershell -File make_cursor.ps1 -OutDir <出力フォルダ>
# 作るもの（ゲームでは2倍で描く）
#   cursor_corner.png … 左上のカギ（6×6）。ゲームでは 90度ずつ回して、四すみに4回描く
#   cursor_dot.png    … 真ん中の点（4×4）
# どちらも体は白。ゲームで色を掛ける（SetDrawBright）。ふちは暗い色なので、明るい背景でも見える
param([string]$OutDir)
Add-Type -AssemblyName System.Drawing

function Col($r, $g, $b, $a = 255) { [System.Drawing.Color]::FromArgb($a, $r, $g, $b) }
$cDark = Col 34 32 52      # ふち（素材の一番暗い色）
$cBody = Col 255 255 255   # 体（白 ＝ 掛けた色がそのまま出る）
$cNone = Col 0 0 0 0       # 透明

# o:ふち c:体 .:透明
$corner = @(
	'oooooo',
	'occcco',
	'ocoooo',
	'oco...',
	'oco...',
	'ooo...'
)
$dot = @(
	'.oo.',
	'occo',
	'occo',
	'.oo.'
)

function Save-Pattern($path, $pattern) {
	$w = $pattern[0].Length
	$h = $pattern.Count
	$bmp = New-Object System.Drawing.Bitmap $w, $h
	for ($y = 0; $y -lt $h; $y++) {
		for ($x = 0; $x -lt $w; $x++) {
			$c = $cNone
			switch ($pattern[$y][$x]) {
				'o' { $c = $cDark }
				'c' { $c = $cBody }
			}
			$bmp.SetPixel($x, $y, $c)
		}
	}
	$bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
	$bmp.Dispose()
}

New-Item -ItemType Directory -Force $OutDir | Out-Null
Save-Pattern (Join-Path $OutDir 'cursor_corner.png') $corner
Save-Pattern (Join-Path $OutDir 'cursor_dot.png') $dot
