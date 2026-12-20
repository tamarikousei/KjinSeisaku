# ゾーン爆撃の爆発と焦げ跡のドット絵を作るスクリプト
# 使い方: powershell -File make_explosion.ps1 -OutDir <出力フォルダ>
# 作るもの（ゲームでは2倍で描く）
#   explosion.png … 48×48 を横に8コマ（白く光る → 炎の玉が広がる → 煙になって消える）
#   scorch.png    … 40×40 の焦げ跡（2倍で 80px ＝ 1マス）
# 色は Alien Takeover の4色（赤・水色・暗い2色）に、炎の白・黄・オレンジを足したもの
param([string]$OutDir)
Add-Type -AssemblyName System.Drawing

function Col($r, $g, $b, $a = 255) { [System.Drawing.Color]::FromArgb($a, $r, $g, $b) }
$cWhite  = Col 255 250 235
$cYellow = Col 255 214 90
$cOrange = Col 245 130 40
$cRed    = Col 167 46 46     # 素材の赤
$cSmoke1 = Col 57 76 98      # 素材の暗い青（明るい煙）
$cSmoke2 = Col 34 32 52      # 素材の一番暗い色（暗い煙・焦げ）
$cSpark  = Col 203 219 252   # 素材の一番明るい色（火花）
$cNone   = Col 0 0 0 0

$frameSize = 48
$frameNum = 8

# コマごとの色の帯（真ん中からの距離 px。0 ならその色は無し）と、煙の残り具合（1 ＝ 全部、0 ＝ なし）
#            白  黄  橙  赤  煙  残り
$frames = @(
	@(5,  8, 10,  0,  0, 1.0),
	@(7, 11, 14, 15,  0, 1.0),
	@(6, 12, 17, 19,  0, 1.0),
	@(3, 10, 16, 20, 22, 1.0),
	@(0,  6, 12, 17, 23, 1.0),
	@(0,  0,  6, 12, 23, 0.85),
	@(0,  0,  0,  6, 22, 0.55),
	@(0,  0,  0,  0, 21, 0.25)
)
$bandColors = @($cWhite, $cYellow, $cOrange, $cRed)

# ざらざら用の乱数（毎回同じ絵になるよう種を固定。コマをまたいで同じ値なので、煙が自然に消えていく）
$rnd = New-Object System.Random 20261220
$noise = New-Object 'double[,]' 64, 64
for ($y = 0; $y -lt 64; $y++) { for ($x = 0; $x -lt 64; $x++) { $noise[$x, $y] = $rnd.NextDouble() } }

# でこぼこの丸にするための、角度ごとの半径の倍率
function Wobble($angle, $seed) {
	return 1.0 + 0.06 * [Math]::Sin(3 * $angle + 1.3 * $seed) + 0.06 * [Math]::Sin(7 * $angle - 0.7 * $seed) + 0.04 * [Math]::Sin(11 * $angle + 2.0 * $seed)
}

$sheet = New-Object System.Drawing.Bitmap ($frameSize * $frameNum), $frameSize
$center = ($frameSize - 1) / 2.0

for ($f = 0; $f -lt $frameNum; $f++) {
	$p = $frames[$f]
	$ox = $f * $frameSize
	for ($y = 0; $y -lt $frameSize; $y++) {
		for ($x = 0; $x -lt $frameSize; $x++) {
			$dx = $x - $center
			$dy = $y - $center
			$d = [Math]::Sqrt($dx * $dx + $dy * $dy) / (Wobble ([Math]::Atan2($dy, $dx)) $f)
			$n = $noise[$x, $y]
			$c = $cNone

			# 炎：内側の帯から順に見る。帯のふち1px はざらざらで外側の色にまぜる（ドット絵のディザ）
			for ($b = 0; $b -lt 4; $b++) {
				$limit = $p[$b]
				if ($limit -le 0) { continue }
				if ($d -le $limit - 1 -or ($d -le $limit -and $n -lt 0.5)) { $c = $bandColors[$b]; break }
			}

			# 煙：炎の外側。3px のかたまりごとに、残り具合が小さいほど穴があく
			$nb = $noise[[int][Math]::Floor($x / 3), [int][Math]::Floor($y / 3)]
			if ($c -eq $cNone -and $p[4] -gt 0 -and $d -le $p[4] -and $nb -lt $p[5]) {
				if ($noise[([int][Math]::Floor($x / 3) + 20), ([int][Math]::Floor($y / 3) + 20)] -lt 0.5 -xor $n -lt 0.15) { $c = $cSmoke1 } else { $c = $cSmoke2 }
			}

			$sheet.SetPixel($ox + $x, $y, $c)
		}
	}

	# 火花：コマ 1〜3 だけ、外に飛び散る点
	if ($f -ge 1 -and $f -le 3) {
		$outer = $p[3]; if ($outer -le 0) { $outer = $p[2] }
		for ($i = 0; $i -lt 12; $i++) {
			$a = $i * [Math]::PI / 6 + 0.26 * $f
			$dist = $outer + 2 + $f * 2 + ($i % 3)
			$sx = [int][Math]::Round($center + [Math]::Cos($a) * $dist)
			$sy = [int][Math]::Round($center + [Math]::Sin($a) * $dist)
			if ($sx -lt 0 -or $sy -lt 0 -or $sx -ge $frameSize -or $sy -ge $frameSize) { continue }
			if ($i % 2 -eq 0) { $sc = $cSpark } else { $sc = $cYellow }
			$sheet.SetPixel($ox + $sx, $sy, $sc)
		}
	}
}

# 焦げ跡：でこぼこの暗い丸＋まわりに飛び散った点
$scorchSize = 40
$scorch = New-Object System.Drawing.Bitmap $scorchSize, $scorchSize
$sc0 = ($scorchSize - 1) / 2.0
for ($y = 0; $y -lt $scorchSize; $y++) {
	for ($x = 0; $x -lt $scorchSize; $x++) {
		$dx = $x - $sc0
		$dy = $y - $sc0
		$d = [Math]::Sqrt($dx * $dx + $dy * $dy) / (Wobble ([Math]::Atan2($dy, $dx)) 3)
		$n = $noise[([int][Math]::Floor($x / 2) + 30), ([int][Math]::Floor($y / 2) + 30)]	# 2px のかたまり
		$c = $cNone
		if ($d -le 13) {
			if ($n -lt 0.3) { $c = $cSmoke1 } else { $c = $cSmoke2 }
		} elseif ($d -le 18 -and $n -lt 0.2) {
			$c = $cSmoke2
		}
		$scorch.SetPixel($x, $y, $c)
	}
}

New-Item -ItemType Directory -Force $OutDir | Out-Null
$sheet.Save((Join-Path $OutDir 'explosion.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$scorch.Save((Join-Path $OutDir 'scorch.png'), [System.Drawing.Imaging.ImageFormat]::Png)
$sheet.Dispose()
$scorch.Dispose()
