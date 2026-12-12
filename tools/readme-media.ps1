# Regenerates the pictures in docs\images from the real character and simulation. Run by hand when Bub's look or
# behaviour changes. Needs a release build (tools\dev.ps1 build) and ffmpeg.
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$budsheet = "$root\build\release\bin\budsheet.exe"
$bub = "$root\resources\characters\bub"
$images = "$root\docs\images"
$frames = "$root\build\readme-media"

if (-not (Test-Path $budsheet)) { throw 'budsheet.exe was not found. Run tools\dev.ps1 build first.' }
if (-not (Get-Command ffmpeg -ErrorAction SilentlyContinue)) { throw 'ffmpeg was not found.' }
if (Test-Path $frames) { Remove-Item -Recurse -Force $frames }

& $budsheet $bub "$images\moods.png" moods; if ($LASTEXITCODE) { exit $LASTEXITCODE }
foreach ($scene in 'hero', 'poke', 'pet', 'drag', 'throw', 'celebrate', 'sleep') {
    & $budsheet $bub "$frames\$scene" film $scene; if ($LASTEXITCODE) { exit $LASTEXITCODE }
    ffmpeg -v error -y -framerate 30 -i "$frames\$scene\frame_%04d.png" -c:v libwebp_anim -pix_fmt yuva420p `
        -quality 82 -compression_level 6 -loop 0 "$images\$scene.webp"; if ($LASTEXITCODE) { exit $LASTEXITCODE }
}
# Shown instead of the animation to people who prefer reduced motion.
Copy-Item "$frames\hero\frame_0110.png" "$images\hero.png"
