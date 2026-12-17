# Cut Content World

Requires Just Cause 2 Steam 1.0.0.2 and an ASI loader that calls InitializeASI.

1. Install the preview in Vortex. Select **Improved AI** for the Enhanced Edition Improved AI spawn settings, or **Vanilla Settings** for the stock game. Set Cut Content World to load after Enhanced Edition if Vortex reports a spawn settings conflict.
2. Deploy and start the game. Visit Panau International Airport and look for pilots and flight attendants inside the terminal. Check both groups of civilians west of the airport map marker, near **9235, 12775** and **9317, 12718**.
3. Confirm the crew use the same idle actions, react normally to heat, and reappear after leaving and returning. Check the airport again during the Roaches mission at the terminal. Share JC2CutContentWorld.log with any issue.

**Demonica Roadhog** puts Demonica in one of the existing cars circling Bandar Selekeh near **9170, 11410**. Follow the cars through a lap and check that she follows the circuit with the other drivers. If the cars get stuck or Demonica does not appear, leave and return to reload the area.

**Test Rickshaw** replaces the first driven Titus ZJ at Bandar Selekeh with a yellow Tuk-Tuk taxi. The cab starts near **9070, 11697** and follows the racing circuit. Leave the area and return to reload the cab. For a boarding capture, wait until the cab slows or stops, then approach a rear door.

**Race Intro** requires Asset Composition 0.7.24 or later. Approach Bandar Selekeh at ground level and press Ctrl+F8 after the prompt. Demonica introduces the Kejahatan Motor Club in the active voice language. Press again after the clip ends to replay it. Check that playback is unavailable outside the circuit and waits for other mission dialogue to finish before you retry. IntroKey accepts 1 through 12 for the function key.

**Challenge 32** adds a start flag near **23995, 13474** in the mountains. The retail mission registry links the race to **Rocket Science** at Gunung Gila Pangkat Facility. Complete that stronghold if the flag stays locked. Check the flag, mission start, first gate, restart and completion. The challenge uses the original title, 19 checkpoints and reward settings. The option skips installation when a loose world, map icon or Challenge 32 start override is present.

**3D Seagulls** requires Asset Composition. Watch a coastal flock from within 90 metres. Check that the body and both wings follow the same bird through turns, and watch the transition to distant sprites. Enhanced Edition's wildlife settings apply normally.

**Colonel Ken Merdeka** uses the early name in the English PDA title, biography, and assassination notification. Check the colonel at Pulau Ombak Ribut. This option skips the patch when another loose localization override is installed.

Set AirportCrew, DemonicaRacer, TaxiTest, DemonicaIntro, Challenge32, Seagulls3D or ColonelMerdeka to 0 in JC2CutContentWorld.ini with the game closed to disable a feature on the next launch. Reinstall in Vortex to change the selected spawn settings. When uninstalling, remove the mod's JC2CutContentWorld-generated folder in dropzone if it remains.

The prebuilt Improved AI option uses the Enhanced Edition spawn settings with SHA-256 9e3617a224096ed37797434c77f79662b0dadfb4d114332384a93a9f3e92157. For Panau Police or any other spawn settings, build the preview with that file as the baseline before installing.

For a manual install, copy the ASI and INI to the game root and copy the selected spawnsettings.bin to dropzone. Keep a backup of any manual spawn settings override.
