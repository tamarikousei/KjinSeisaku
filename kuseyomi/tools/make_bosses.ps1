# ボスのドット絵を作るスクリプト（Alien Takeover と同じ4色・同じ描き方）
# 使い方: powershell -File make_bosses.ps1 -OutDir <出力フォルダ>
param([string]$OutDir)
Add-Type -AssemblyName System.Drawing

$F = 72   # 1コマの大きさ

function Col($r, $g, $b, $a = 255) { [System.Drawing.Color]::FromArgb($a, $r, $g, $b) }
$cBody  = Col 57 76 98
$cDark  = Col 34 32 52
$cRed   = Col 167 46 46
$cLight = Col 203 219 252
function Br($c) { New-Object System.Drawing.SolidBrush $c }
$bBody = Br $cBody; $bDark = Br $cDark; $bRed = Br $cRed; $bLight = Br $cLight

function Ell($g, $br, $cx, $cy, $rx, $ry) {
	$g.FillEllipse($br, [float]($cx - $rx), [float]($cy - $ry), [float](2 * $rx), [float](2 * $ry))
}
function Poly($g, $br, [double[]]$xy) {
	$pts = New-Object 'System.Drawing.PointF[]' ($xy.Length / 2)
	for ($i = 0; $i -lt $pts.Length; $i++) { $pts[$i] = New-Object System.Drawing.PointF([float]$xy[2 * $i], [float]$xy[2 * $i + 1]) }
	$g.FillPolygon($br, $pts)
}
function Ln($g, $c, $w, $x1, $y1, $x2, $y2) {
	$p = New-Object System.Drawing.Pen($c, [float]$w)
	$p.StartCap = 'Round'; $p.EndCap = 'Round'
	$g.DrawLine($p, [float]$x1, [float]$y1, [float]$x2, [float]$y2)
	$p.Dispose()
}
# 触手：根元(x,y)から角度 ang の向きへ、長さ len、太さ w0→1、ゆれ sway
function Tentacle($g, $c, $x, $y, $ang, $len, $w0, $sway, $phase) {
	$n = 10
	$px = $x; $py = $y
	for ($i = 1; $i -le $n; $i++) {
		$k = $i / $n
		$a = $ang + [Math]::Sin($phase + $k * 3.0) * $sway * $k
		$nx = $px + [Math]::Cos($a) * $len / $n
		$ny = $py + [Math]::Sin($a) * $len / $n
		$w = $w0 + (1 - $w0) * $k
		Ln $g $c $w $px $py $nx $ny
		$px = $nx; $py = $ny
	}
}
# 赤い光（構え）：半透明の円を重ねる
function Glow($g, $cx, $cy, $r, $level) {
	if ($level -le 0) { return }
	$b1 = Br (Col 167 46 46 ([int](40 + 50 * $level)))
	Ell $g $b1 $cx $cy ($r * $level + 2) ($r * $level + 2)
	$b1.Dispose()
}

# ---------------- ボスごとの描き方 ----------------
# $t: 動きの進み具合（0〜1 で一周）、$c: 構えの強さ（0〜1）、$fire: 撃った瞬間か
function Draw-Locator($g, $t, $c, $fire) {
	$ph = $t * 2 * [Math]::PI
	$bob = [Math]::Sin($ph) * 1.5
	$hx = 40; $hy = 22 + $bob
	# しっぽ（後ろ→下へ巻く）と、奥の細い触手
	Tentacle $g $cDark ($hx - 6) ($hy + 8) 2.2 26 4 0.5 ($ph + 1)
	Tentacle $g $cBody ($hx - 2) ($hy + 10) 1.75 40 7 0.6 $ph
	Tentacle $g $cBody ($hx + 6) ($hy + 9) 1.2 18 3 0.7 ($ph + 2)
	# 頭
	Ell $g $bBody $hx $hy 13 12
	Ell $g $bDark ($hx - 7) ($hy - 9) 3 2
	# 大きな目（スコープ）
	Glow $g ($hx + 4) $hy 12 $c
	Ell $g $bDark ($hx + 4) $hy 7 7
	Ell $g $bRed ($hx + 4) $hy 4 4
	Ell $g $bDark ($hx + 5) $hy 1.5 1.5
	if ($fire) { Ln $g $cRed 3 ($hx + 10) $hy 71 $hy; Ell $g $bLight ($hx + 4) $hy 2 2 }
}

function Draw-Tracker($g, $t, $c, $fire) {
	$ph = $t * 2 * [Math]::PI
	$crouch = 3 * $c
	$by = 38 + $crouch + [Math]::Sin($ph * 2) * 1
	# 奥の足（影の色）
	foreach ($k in 0, 1) {
		$s = [Math]::Sin($ph + $k * [Math]::PI + 1.5) * 5
		$fx = 22 + $k * 22
		Ln $g $cDark 3 $fx ($by + 2) ($fx - 6 + $s) ($by + 14); Ln $g $cDark 3 ($fx - 6 + $s) ($by + 14) ($fx - 2 + $s) ($by + 30)
	}
	# 胴（こぶ）
	Poly $g $bBody @(10, ($by + 6), 16, ($by - 10), 30, ($by - 16), 46, ($by - 12), 56, ($by - 2), 50, ($by + 8), 24, ($by + 10))
	Ell $g $bDark 26 ($by - 9) 6 3
	# 頭と顔の触手
	$hx = 58; $hy = $by
	Ell $g $bBody $hx $hy 8 7
	foreach ($i in 0, 1, 2) { Tentacle $g $cBody ($hx + 1 + $i * 3) ($hy + 5) 1.4 (10 + $i) 2.5 0.4 ($ph + $i) }
	# 目（4つ）
	Glow $g ($hx + 2) ($hy - 2) 10 $c
	foreach ($e in @(@(-1, -4), @(4, -4), @(0, 0), @(5, 0))) { Ell $g $bRed ($hx + $e[0]) ($hy + $e[1]) 1.3 1.3 }
	# 手前の足
	foreach ($k in 0, 1) {
		$s = [Math]::Sin($ph + $k * [Math]::PI) * 6
		$fx = 18 + $k * 26
		Ln $g $cBody 4 $fx ($by + 4) ($fx + 4 + $s) ($by + 14); Ln $g $cBody 3 ($fx + 4 + $s) ($by + 14) ($fx + $s) ($by + 31)
	}
	if ($fire) { Ell $g $bLight ($hx + 2) ($hy - 2) 3 3 }
}

function Draw-Fortress($g, $t, $c, $fire) {
	$rot = $t * [Math]::PI / 4   # 1周で砲門1つぶん回る（つなぎ目が見えない）
	$cx = 36; $cy = 34
	# 短い足
	foreach ($k in -1, 0, 1) { Ln $g $cDark 4 ($cx + $k * 10) ($cy + 14) ($cx + $k * 14) ($cy + 30) }
	# 砲門（8つ）
	for ($i = 0; $i -lt 8; $i++) {
		$a = $rot + $i * [Math]::PI / 4
		$ox = $cx + [Math]::Cos($a) * 20; $oy = $cy + [Math]::Sin($a) * 20
		Ln $g $cBody 6 $cx $cy $ox $oy
		Ell $g $bDark $ox $oy 3.5 3.5
		Ell $g $bRed $ox $oy (1 + 1.5 * $c) (1 + 1.5 * $c)
	}
	# 殻
	Ell $g $bBody $cx $cy 16 16
	Ell $g $bDark $cx $cy 11 11
	Ell $g $bBody $cx $cy 8 8
	Glow $g $cx $cy 14 $c
	Ell $g $bRed $cx $cy 4 4
	if ($fire) { Ell $g $bLight $cx $cy 2.5 2.5 }
}

function Draw-Mirror($g, $t, $c, $fire) {
	$ph = $t * 2 * [Math]::PI
	$bob = [Math]::Abs([Math]::Sin($ph)) * 2
	$top = 24 - $bob
	# 足（歩く）
	$s = [Math]::Sin($ph) * 7
	Ln $g $cDark 4 34 ($top + 26) (32 - $s) ($top + 46)
	Ln $g $cBody 4 40 ($top + 26) (42 + $s) ($top + 46)
	# 胴
	Poly $g $bBody @(26, $top, 48, $top, 44, ($top + 28), 30, ($top + 28))
	Ell $g $bDark 37 ($top + 14) 4 6
	# 2つの頭（左右に分かれる）
	Ln $g $cBody 4 31 $top 27 ($top - 8)
	Ln $g $cBody 4 43 $top 47 ($top - 8)
	Ell $g $bBody 26 ($top - 12) 5.5 5.5
	Ell $g $bBody 48 ($top - 12) 5.5 5.5
	Glow $g 26 ($top - 12) 7 $c
	Glow $g 48 ($top - 12) 7 $c
	foreach ($hx in 26, 48) { Ell $g $bRed ($hx - 1.5) ($top - 13) 1.2 1.2; Ell $g $bRed ($hx + 1.5) ($top - 13) 1.2 1.2 }
	# 刃のような腕（構えるほど上がる）
	$lift = 18 * $c
	Ln $g $cDark 3 27 ($top + 4) (12) ($top + 22 - $lift)
	Ln $g $cBody 3 47 ($top + 4) (64) ($top + 22 - $lift)
	if ($fire) { Ln $g $cRed 3 64 ($top + 4) 71 ($top - 6); Ln $g $cRed 3 12 ($top + 4) 2 ($top - 6) }
}

function Draw-Core($g, $t, $c, $fire) {
	$ph = $t * 2 * [Math]::PI
	$cx = 36; $cy = 30 + [Math]::Sin($ph) * 1.5
	# 下にたれる触手
	foreach ($i in -1, 1) { Tentacle $g $cDark ($cx + $i * 7) ($cy + 9) (1.57 + $i * 0.3) 24 4 0.5 ($ph + $i) }
	Tentacle $g $cBody $cx ($cy + 10) 1.57 28 5 0.5 $ph
	# 輪
	$ringC = if ($c -gt 0.5) { $cRed } else { $cBody }
	$p = New-Object System.Drawing.Pen($ringC, [float]3)
	$g.DrawEllipse($p, [float]($cx - 22), [float]($cy - 22), [float]44, [float]44)
	$p.Dispose()
	# 輪のまわりを回るかけら（4つ。1周で90度回るので、つなぎ目が見えない）
	for ($i = 0; $i -lt 4; $i++) {
		$a = $ph / 4 + $i * [Math]::PI / 2
		$fx = $cx + [Math]::Cos($a) * 22; $fy = $cy + [Math]::Sin($a) * 22
		Poly $g $bBody @($fx, ($fy - 4), ($fx + 3), $fy, $fx, ($fy + 4), ($fx - 3), $fy)
	}
	# 本体と大きな目
	Ell $g $bBody $cx $cy 13 13
	Glow $g $cx $cy 12 $c
	Ell $g $bDark $cx $cy 8 (6 + 2 * $c)
	Ell $g $bRed $cx $cy (4 + 1.5 * $c) (4 + 1.5 * $c)
	Ell $g $bDark $cx $cy 1 3
	if ($fire) { Ell $g $bLight $cx $cy 3 3 }
}

# ---------------- コマを並べて1枚の横長画像にする ----------------
function New-Frame {
	$b = New-Object System.Drawing.Bitmap($F, $F, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
	$g = [System.Drawing.Graphics]::FromImage($b)
	$g.SmoothingMode = 'None'; $g.PixelOffsetMode = 'Half'
	$g.Clear([System.Drawing.Color]::Transparent)
	return @($b, $g)
}
function Save-Sheet($frames, $path) {
	$sheet = New-Object System.Drawing.Bitmap(($F * $frames.Count), $F, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
	$g = [System.Drawing.Graphics]::FromImage($sheet)
	$g.Clear([System.Drawing.Color]::Transparent)
	for ($i = 0; $i -lt $frames.Count; $i++) { $g.DrawImageUnscaled($frames[$i], $i * $F, 0) }
	$g.Dispose()
	$sheet.Save($path, [System.Drawing.Imaging.ImageFormat]::Png)
	$sheet.Dispose()
}

# やられ：1コマ目の絵を、だんだん崩して消す（赤いかけらが飛ぶ）
function Make-Die($base) {
	$rnd = New-Object System.Random 7
	$frames = @()
	# ピクセルごとに「消える順番」を先に決めておく（毎コマ同じ順番で消えていく）
	$order = New-Object 'double[,]' $F, $F
	for ($x = 0; $x -lt $F; $x++) { for ($y = 0; $y -lt $F; $y++) { $order[$x, $y] = $rnd.NextDouble() } }
	for ($k = 0; $k -lt 9; $k++) {
		$b = New-Object System.Drawing.Bitmap($F, $F, [System.Drawing.Imaging.PixelFormat]::Format32bppArgb)
		$gone = $k / 9.0
		$drop = [int]($k * 1.5)
		for ($x = 0; $x -lt $F; $x++) {
			for ($y = 0; $y -lt $F; $y++) {
				$p = $base.GetPixel($x, $y)
				if ($p.A -eq 0) { continue }
				if ($order[$x, $y] -lt $gone) { continue }
				$ny = $y + [int]($drop * $order[$x, $y])
				if ($ny -ge $F) { continue }
				$col = $p
				if ($k -le 1) { $col = $cLight }                       # 最初は白く光る
				elseif ($order[$x, $y] -lt $gone + 0.08) { $col = $cRed }  # 崩れる境目は赤
				$b.SetPixel($x, $ny, $col)
			}
		}
		# 赤いかけら
		$g = [System.Drawing.Graphics]::FromImage($b)
		$r2 = New-Object System.Random (100 + $k)
		if ($k -ge 2) {
			for ($i = 0; $i -lt 10; $i++) {
				$a = $r2.NextDouble() * 6.28; $d = 6 + $k * 3 + $r2.NextDouble() * 6
				$g.FillRectangle($bRed, [float](36 + [Math]::Cos($a) * $d), [float](36 + [Math]::Sin($a) * $d), 2, 2)
			}
		}
		$g.Dispose()
		$frames += $b
	}
	return , $frames
}

$bosses = @(
	@{ Name = 'locator';  Draw = ${function:Draw-Locator} },
	@{ Name = 'tracker';  Draw = ${function:Draw-Tracker} },
	@{ Name = 'fortress'; Draw = ${function:Draw-Fortress} },
	@{ Name = 'mirror';   Draw = ${function:Draw-Mirror} },
	@{ Name = 'core';     Draw = ${function:Draw-Core} }
)

New-Item -ItemType Directory -Force $OutDir | Out-Null
foreach ($boss in $bosses) {
	# 移動：8コマで一周
	$move = @()
	for ($i = 0; $i -lt 8; $i++) {
		$fg = New-Frame; & $boss.Draw $fg[1] ($i / 8.0) 0 $false; $fg[1].Dispose(); $move += $fg[0]
	}
	# 攻撃：8コマ。0〜4 で光をためて、5 で撃つ、6〜7 で戻る（fireFrame_ = 5）
	$charge = @(0.2, 0.4, 0.6, 0.8, 1.0, 1.0, 0.5, 0.2)
	$atk = @()
	for ($i = 0; $i -lt 8; $i++) {
		$fg = New-Frame; & $boss.Draw $fg[1] 0 $charge[$i] ($i -eq 5); $fg[1].Dispose(); $atk += $fg[0]
	}
	$die = Make-Die $move[0]
	Save-Sheet $move "$OutDir\$($boss.Name)_move.png"
	Save-Sheet $atk  "$OutDir\$($boss.Name)_attack.png"
	Save-Sheet $die  "$OutDir\$($boss.Name)_die.png"
	foreach ($b in $move + $atk + $die) { $b.Dispose() }
	"made $($boss.Name)"
}
