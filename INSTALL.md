# Cut Content World

Requires Just Cause 2 Steam 1.0.0.2 and an ASI loader that calls InitializeASI.

1. Install the preview in Vortex. Select **Improved AI** for the Enhanced Edition Improved AI spawn settings, or **Vanilla Settings** for the stock game. Set Cut Content World to load after Enhanced Edition if Vortex reports a spawn settings conflict.
2. Deploy and start the game. Visit Panau International Airport and look for pilots and flight attendants inside the terminal. Check both groups of civilians west of the airport map marker, near **9235, 12775** and **9317, 12718**.
3. Confirm the crew use the same idle actions, react normally to heat, and reappear after leaving and returning. Check the airport again during the Roaches mission at the terminal. Share JC2CutContentWorld.log with any issue.

Set AirportCrew=0 in JC2CutContentWorld.ini with the game closed to restore the original civilians on the next launch. Reinstall in Vortex to change the selected spawn settings. When uninstalling, remove dropzone/JC2CutContentWorld-generated/f1m03.interiors.nlz if it remains.

The prebuilt Improved AI option uses the Enhanced Edition spawn settings with SHA-256 9e3617a224096ed37797434c77f79662b0dadfb4d114332384a93a9f3e92157. For Panau Police or any other spawn settings, build the preview with that file as the baseline before installing.

For a manual install, copy the ASI and INI to the game root and copy the selected spawnsettings.bin to dropzone. Keep a backup of any manual spawn settings override.
