param(
    [Parameter(Mandatory)][string]$Game,
    [Parameter(Mandatory)][string]$EnhancedSpawnSettings,
    [Parameter(Mandatory)][string]$Zlib,
    [string]$Schema
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$repo = $PSScriptRoot
$game = (Resolve-Path -LiteralPath $Game).Path
$enhanced = (Resolve-Path -LiteralPath $EnhancedSpawnSettings).Path
$zlib = (Resolve-Path -LiteralPath $Zlib).Path
$archives = Join-Path $game 'archives_win32'
$build = Join-Path $repo 'build/win32'
$stage = Join-Path $repo 'build/preview-0.6.2'
$extension = Join-Path (Split-Path $repo) 'Vortex Extension'
$release = Join-Path $repo 'releases/JC2-Cut-Content-World-0.6.2-preview.zip'

if (Test-Path -LiteralPath $release) {
    throw 'This preview version already has an archive.'
}

$options = @('-S', $repo, '-B', $build, '-G', 'Visual Studio 18 2026', '-A', 'Win32',
    "-DZLIB_INCLUDE_DIR=$zlib/include", "-DZLIB_LIBRARY_RELEASE=$zlib/lib/zs.lib",
    "-DZLIB_LIBRARY_DEBUG=$zlib/debug/lib/zsd.lib")
cmake @options
cmake --build $build --config Release -- /m:1 /nodeReuse:false
cmake --install $build --config Release --prefix $stage

$variants = Join-Path $stage 'fomod/Options'
New-Item -ItemType Directory -Force -Path "$variants/Vanilla", "$variants/Enhanced" | Out-Null
$tool = Join-Path $build 'Release/WorldTool.exe'
& $tool stock-registry $archives "$variants/Vanilla/spawnsettings.bin"
& $tool patch-registry $enhanced "$variants/Enhanced/spawnsettings.bin"
$airport = Join-Path $repo 'build/test-airport.nlz'
$demonica = Join-Path $repo 'build/test-demonica.nlz'
$taxi = Join-Path $repo 'build/test-taxi.nlz'
$racerTaxi = Join-Path $repo 'build/test-demonica-taxi.nlz'
$colonel = Join-Path $repo 'build/test-colonel.csv'
$challenge = Join-Path $repo 'build/test-challenge32'
& $tool airport $archives $airport
& $tool demonica $archives $demonica
& $tool taxi $archives $taxi
& $tool demonica-taxi $archives $racerTaxi
& $tool colonel $archives $colonel
& $tool challenge32 $archives $challenge
python "$repo/tools/verify.py" $archives $enhanced $stage $airport $demonica $taxi $racerTaxi $colonel $challenge "$game/JustCause2.exe"
& "$build/Release/SeagullProbe.exe"
$probe = Join-Path $build 'Release/IntroProbe.exe'
foreach ($language in 'eng', 'fre', 'ger', 'ita', 'rus', 'spa') {
    & $probe "$game/fmodex.dll" "$game/sound/fmod/Dialog_Mission Specific_${language}.fsb"
}
node "$repo/tools/fomod.cjs" $stage $repo $extension

New-Item -ItemType Directory -Force -Path (Split-Path $release) | Out-Null
$preview = Join-Path $repo 'build/JC2-Cut-Content-World-0.6.2-preview.zip'
Compress-Archive -Path "$stage/*" -DestinationPath $preview -Force
$validation = @{ Archive = $preview; Unified = $true }
if ($Schema) {
    $validation.Schema = (Resolve-Path -LiteralPath $Schema).Path
}
& "$extension/tools/test-fomod.ps1" @validation
Move-Item -LiteralPath $preview -Destination $release
