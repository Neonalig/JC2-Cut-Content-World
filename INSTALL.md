# Cut Content World

Requires Asset Composition 0.13.0 or later. Enable the ZIP in Vortex and deploy. Configure world features in the in-game Mods menu. 3D Seagulls, Motor Club, Motor Club Key, Base Response Radius and Diagnostic Logging apply without a restart. Airport Crew, Demonica Racer, Challenge 32 and Colonel Merdeka need a restart. The mod generates the stock spawn registry and world changes from the installed game. Compatible loose spawn registries are composed from the installed file at startup.

## Playtest

1. Deploy and start the game. Visit Panau International Airport and look for pilots and flight attendants inside the terminal. Check both groups of civilians west of the airport map marker, near **9235, 12775** and **9317, 12718**.
2. Confirm the crew use the same idle actions, react normally to heat, and reappear after leaving and returning. Check the airport again during the Roaches mission at the terminal. Share JC2CutContentWorld.log with any issue.

**Demonica Roadhog** puts Demonica in one of the existing cars circling Bandar Selekeh near **9170, 11410**. Follow the cars through a lap and check that she follows the circuit with the other drivers. If the cars get stuck or Demonica does not appear, leave and return to reload the area.


**Race Intro** requires Asset Composition 0.9.5 or later. Demonica introduces the Motor Club once per session on your first visit on foot to the Bandar Selekeh track in free roam without active heat. Caution is fine.

**Challenge 32** adds a start flag near **23995, 13474** in the mountains. The retail mission registry links the race to **Rocket Science** at Gunung Gila Pangkat Facility. Complete that stronghold if the flag stays locked. Check the flag, mission start, first gate, restart and completion. The challenge uses the original title, 19 checkpoints and reward settings. The option skips installation when a loose world, map icon or Challenge 32 start override is present.

**3D Seagulls** requires Asset Composition. Watch a coastal flock from within 90 metres. Check that the body and both wings follow the same bird through turns, and watch the transition to distant sprites. Enhanced Edition's wildlife settings apply normally.

**Colonel Ken Merdeka** is the original name of Colonel Relutzu, still referenced in Colonel Lee's PDA entry. The option uses it in the English PDA title, biography, and assassination notification. Check the colonel at Pulau Ombak Ribut. This option skips the patch when another loose localization override is installed.

**Kenwall Climate Paint** needs Cut Content Vehicles with Kenwall Paint set to Dynamic Paint. Turn on Diagnostic Logging. Find Kenwall fire trucks in the snowy mountains, the desert and the jungle. Snow trucks should be mostly grey, desert trucks mostly yellow, and jungle trucks either. Share the Kenwall lines from JC2CutContentWorld.log, including any line saying the climate paint was skipped.

**Military Base Response** needs Panau Police and Cut Content Vehicles with Police Response set to Military Near Bases. Base Response Radius shows in the Mods menu only while the Panau Police heatspawn.bin is deployed. Turn on Diagnostic Logging.

1. Check JC2CutContentWorld.log for `Installed the military base heat response` and, after loading a save, `The heat table fills custom1`.
2. Raise heat inside a military base, for example Kem Komander Sutherland near **7365, 19214**. Check police and military vehicles respond, and the log line reports the distance and `Swapped in the custom1 group`.
3. Lose the heat. Check the log reports `Restored the police government group`.
4. Raise heat in a town well away from bases. Check only police respond and the log reports `Kept the police government group`.
5. Lower Base Response Radius and repeat step 2 from the base edge to check the radius applies without a restart.

When uninstalling, remove the mod's JC2CutContentWorld-generated folder in dropzone if it remains.

## Motor Club Time Trial

Motor Club Time Trial is preselected under Race Dialogue (DemonicaIntro=2). Motor Club Key sets the trial key, held with Ctrl. The default is F8. Requires Asset Composition 0.9.5 or later. Drive onto the Bandar Selekeh circuit near X9159 Y11700 in free roam. Press Ctrl+F8 to start or cancel, or Ctrl with the key set in Motor Club Key. Rebind the key in the Mods menu and check that the toast shows the new key. Follow the circuit in either direction and return to your starting section. Leaving the road for 3.5 seconds, skipping sections or changing cars ends the run.

The time trial uses the original AI path and Demonica's localized race recordings. The new time limits start at 180 seconds and fall by 15 seconds per win to 120 seconds. Progress lasts for the current session. The trial awards no money or campaign progress.

Test a complete lap, a shortcut, a timeout and a second lap after winning. Check for start, result and failure lines when the dialogue channel is free.

## Live Settings

1. Turn on Diagnostic Logging in the Mods menu without restarting. Check JC2CutContentWorld.log gains an `Applied saved settings` line and keeps the startup lines above it.
2. Near a coastal flock, toggle 3D Seagulls in the Mods menu and resume. Check the birds switch between 3D models and sprites at once.
3. Start a timed lap, pause and set Motor Club to Introduction. Check the running lap still finishes or cancels normally, then the Time Trial toast no longer appears on the circuit. Set it back to Introduction and Trial and check the toast returns.
4. Change Motor Club Key mid-session. Check the Time Trial toast and the lap key use the new key without a restart.
