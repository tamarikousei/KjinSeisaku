# 敵の弾のドット絵を作るスクリプト（Alien Takeover と同じ4色に合わせる）
# 使い方: powershell -File make_shots.ps1 -OutDir <出力フォルダ>
# 作るもの（どちらも 8×8。ゲームでは2倍で描く → 16×16 ＝ 当たり判定と同じ大きさ）
#   enemy_shot.png       … 体。白いところに敵の色が掛かる（SetDrawBright）。ふちは暗い色なので、色を掛けても暗いまま
#   enemy_shot_shine.png … 光。色を掛けずに上から重ねる（左上の明るい点）
param([string]$OutDir)
Add-Type -AssemblyName System.Drawing

function Col($r, $g, $b, $a = 255) { [System.Drawing.Color]::FromArgb($a, $r, $g, $b) }
$cDark  = Col 34 32 52      # ふち（素材の一番暗い色）
$cBody  = Col 255 255 255   # 体（白 ＝ 敵の色がそのまま出る）
$cShade = Col 150 150 165   # 影（色が掛かると、少し暗い敵の色になる）
$cLight = Col 203 219 252   # 光（素材の一番明るい色）
$cNone  = Col 0 0 0 0       # 透明

# o:ふち c:体 s:影 w:光（体の絵では c と同じ。光の絵にだけ出す） .:透明
$pattern = @(
	'..oooo..',
	'.occcco.',
	'ocwwccso',
	'ocwcccso',
	'occccsso',
	'occcssso',
	'.osssso.',
	'..oooo..'
)

function Save-Shot($path, $isShine) {
	$bmp = New-Object System.Drawing.Bitmap 8, 8
	for ($y = 0; $y -lt 8; $y++) {
		for ($x = 0; $x -lt 8; $x++) {
			$ch = $pattern[$y][$x]
			$c = $cNone
			if ($isShine) {
				if ($ch -eq 'w') { $c = $cLight }
			} else {
				switch ($ch) {
					'o' { $c = $cDark }
					'c' { $c = $cBody }
					'w' { $c = $cBody }
					's' { $c = $cShade }
				}
			}
			$bmp.SetPixel($x, $y, $c)
		}
	}
	$bmp.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
	$bmp.Dispose()
}

New-Item -ItemType Directory -Force $OutDir | Out-Null
Save-Shot (Join-Path $OutDir 'enemy_shot.png') $false
Save-Shot (Join-Path $OutDir 'enemy_shot_shine.png') $true
