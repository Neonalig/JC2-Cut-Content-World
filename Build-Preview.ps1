param(
    [Parameter(Mandatory)][string]$Game,
    [string]$Schema
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $true
$extension = Join-Path (Split-Path $PSScriptRoot) 'Vortex Extension'
& "$extension/build-fomods.ps1" -Project 'Cut Content World' -Configuration Release -GamePath $Game -Schema $Schema
