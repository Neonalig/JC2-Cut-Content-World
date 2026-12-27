# Cut Content World

![Cut Content World](artwork/cover.png)

- **Airport Crew** puts two pilots and two flight attendants to work at Panau International Airport.
- **Demonica Racer** puts Demonica Roadhog behind the wheel of a Titus ZJ in the ambient Bandar Selekeh race.
- **Challenge 32** restores the start flag and map icon for the original race.
- **Roadhog Race** adds a timed challenge at Bandar Selekeh. Drive through the first of 19 rings to start the clock and hear Demonica's introduction. The game records your best time.
- **Colonel Merdeka** restores the name used in Colonel Lee's biography.
- **3D Seagulls** gives nearby birds moving wings that follow the original flock.

## Wildlife

Lived In is the default. Spawn Speed sets the camera speed above which new birds and insects stop appearing. Range affects birds, insects and fish. Custom lets you adjust the settings yourself.

| Preset | Birds | Insects | Fish | Scorpions | Spawn Speed | Range |
| --- | --- | --- | --- | --- | --- | --- |
| Stock | 64 | 32 | 128 | 2 | about 22 km/h | 100% |
| Quiet | 96 | 48 | 128 | 4 | 140 km/h | 100% |
| Lived In | 160 | 96 | 160 | 6 | 360 km/h | 130% |
| Busy | 256 | 160 | 256 | 10 | 720 km/h | 160% |

With [Cut Content Vehicles](https://github.com/Neonalig/JC2-Cut-Content-Vehicles), Dynamic Paint follows the climate and Military Near Bases uses your Base Response Radius. The default is 600 m. The response lasts until heat returns to zero.

The mod reads your installed archives at startup and preserves compatible loose spawn entries. See [wildlife, race and restoration notes](WORLD.md).

## Installation

Requires Steam Just Cause 2, a Win32 ASI loader and [Asset Composition](https://github.com/Neonalig/JC2-Asset-Composition). Install and deploy the ZIP through Vortex. Open **Mods > Cut Content World** in the main or pause menu. Restart after changing races, airport crew, wildlife or Colonel Merdeka.

- [Installation and testing](INSTALL.md)
- [Find Just Cause 2 mods on Nexus Mods](https://www.nexusmods.com/games/justcause2/mods)
- [Download Vortex](https://www.nexusmods.com/site/mods/1)

## Build

Keep [Asset Composition](https://github.com/Neonalig/JC2-Asset-Composition) and [Vortex Extension](https://github.com/Neonalig/JC2-Vortex-Extension) beside this repository. Set `VCPKG_ROOT` for zlib. Run from the parent folder with PowerShell 7.4+, Node.js, CMake and Visual Studio's Win32 C++ tools.

```powershell
& './Vortex Extension/build-fomods.ps1' -Project 'Cut Content World'
```

The ZIP goes in `releases/`.

Just Cause 2 © 2010 Square Enix Ltd. Developed by Avalanche Studios. All game assets, trademarks and other third-party materials belong to their respective owners. This unofficial project is not affiliated with or endorsed by Square Enix or Avalanche Studios.
