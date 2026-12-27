# Cut Content World

Requires [Asset Composition](https://github.com/Neonalig/JC2-Asset-Composition). Enable the ZIP in Vortex and deploy. Configure world features in the in-game Mods menu. 3D Seagulls, Base Response Radius and Diagnostic Logging apply without a restart. Airport Crew, Demonica Racer, Challenge 32, Roadhog Race, the Wildlife settings and Colonel Merdeka need a restart. The mod generates the stock spawn registry and world changes from the installed game. Compatible loose spawn registries are composed from the installed file at startup.

## Playtest

1. Deploy and start the game. Visit Panau International Airport and look for pilots and flight attendants inside the terminal. Check both groups of civilians west of the airport map marker, near **9235, 12775** and **9317, 12718**.
2. Confirm the crew use the same idle actions, react normally to heat, and reappear after leaving and returning. Check the airport again during the Roaches mission at the terminal. Share CutContentWorld.log with any issue.

**Demonica Roadhog** puts Demonica in one of the existing cars circling Bandar Selekeh near **9170, 11410**. Follow the cars through a lap and check that she follows the circuit with the other drivers. If the cars get stuck or Demonica does not appear, leave and return to reload the area.


**Roadhog Race** adds a start flag and tyre stack near **9141, 11691** on the Bandar Selekeh circuit, with a sports car parked beside it. It needs a restart and is available after the first Agency mission. Turn on Diagnostic Logging and check CutContentWorld.log for `Roadhog Race published from the installed game`.

1. Find the new challenge icon on the PDA map. Walk to the flag and accept the race. Check the title reads Bandar Selekeh Circuit.
2. Get in the parked car and drive through the first ring. Check the timer starts and Demonica's introduction plays with a subtitle.
3. Follow the GPS arrows through all 19 rings, one lap heading west from the start. Check each ring adds 7 seconds and the last ring is back at the start.
4. Finish and check the win line and the best time in the PDA. Restart from the checkpoint once, then let the timer run out and check the fail taunt.
5. Note any ring that sits off the road or inside a wall, and whether the flag or car spawns inside the terrain.

Back up your save first. The race adds a mission record, so the challenge total rises by one while the option is on. Turning it off later removes the race. Check the save loads and the completion count both with the option on and off.

**Challenge 32** adds a start flag near **23995, 13474** in the mountains. The retail mission registry links the race to **Rocket Science** at Gunung Gila Pangkat Facility. Complete that stronghold if the flag stays locked. Check the flag, mission start, first gate, restart and completion. The challenge uses the original title, 19 checkpoints and reward settings. The option skips installation when a loose world, map icon or Challenge 32 start override is present.

**3D Seagulls** requires Asset Composition. Watch a coastal flock from within 90 metres. Check that the body and both wings follow the same bird through turns, and watch the transition to distant sprites. [Enhanced Edition](https://github.com/Neonalig/JC2-Enhanced-Edition-FOMOD)'s wildlife settings apply normally.

**Wildlife** needs a restart. The default preset is Lived In. Turn on Diagnostic Logging and check CutContentWorld.log for `Wildlife published from the installed game` and the `Wildlife preset Lived In` line listing counts, speed and ranges. A census line follows every minute while a save is loaded: it gives your position, climate zone, live birds and insects with those near you, fish and scorpions. Share a few census lines from each place below.

1. **Beach.** Stand on a beach or a river bank in the daytime. Within a minute, check gulls fly low over the shore and water and the census shows gulls within 100 m. Drive along the coast road at 80-100 km/h and check new gulls keep appearing ahead.
2. **Jungle.** Walk into the jungle. Check small birds flit near the canopy, butterflies and dragonflies hover near plants, and the census shows insects within 30 m. Look for the new crane fly and yellow brimstone butterfly.
3. **Town.** Stand in a village or Panau City street. Check birds pass overhead and the census never reads zero birds within 100 m after a minute.
4. **Mountains and desert.** Check soaring birds circle high over hills and desert. In the desert, check scorpions appear near you within a minute or two.
5. **Night.** Wait until night and repeat one spot. Birds and insects keep flying; the game has no night creatures of its own.
6. **Travel.** Fly a plane or helicopter low over jungle at 200 km/h. Check birds still show up below and beside you.
7. **Frame rate.** Compare the frame rate at a busy beach with Lived In and Busy. Switch to Quiet if Busy costs too much.

A loose creatures.bin, such as Enhanced Edition's More Wildlife, is the base the preset composes over: higher limits and ranges in it are kept. The log should show `Wildlife composed over the loose override dropzone\creatures.bin.` and `Wildlife limits: 75 birds, 50 insects, 100 fish, 1 scorpions in the override, 160 birds, 96 insects, 160 fish, 6 scorpions composed.` for Lived In over More Wildlife, and the census should count 160 bird slots. Drive through jungle and along a coast at 60-100 km/h: birds should keep appearing ahead while you drive. In the desert, look for scorpions on the ground.

**Colonel Ken Merdeka** is the original name of Colonel Relutzu, still referenced in Colonel Lee's PDA entry. The option uses it in the English PDA title, biography, and assassination notification. Check the colonel at Pulau Ombak Ribut. This option skips the patch when another loose localization override is installed.

**Kenwall Climate Paint** needs [Cut Content Vehicles](https://github.com/Neonalig/JC2-Cut-Content-Vehicles) with Kenwall Paint set to Dynamic Paint. Turn on Diagnostic Logging. Find Kenwall fire trucks in the snowy mountains, the desert and the jungle. Snow trucks should be mostly grey, desert trucks mostly yellow, and jungle trucks either. Share the Kenwall lines from CutContentWorld.log, including any line saying the climate paint was skipped.

**Military Base Response** needs Panau Police and Cut Content Vehicles with Police Response set to Military Near Bases. Base Response Radius shows in the Mods menu only while the Panau Police heatspawn.bin is deployed. Turn on Diagnostic Logging.

1. Check CutContentWorld.log for `Installed the military base heat response` and, after loading a save, `The heat table fills custom1`.
2. Raise heat inside a military base, for example Kem Komander Sutherland near **7365, 19214**. Check police and military vehicles respond, and the log line reports the distance and `Swapped in the custom1 group`.
3. Lose the heat. Check the log reports `Restored the police government group`.
4. Raise heat in a town well away from bases. Check only police respond and the log reports `Kept the police government group`.
5. Lower Base Response Radius and repeat step 2 from the base edge to check the radius applies without a restart.

When uninstalling, remove the mod's CutContentWorld-generated folder in dropzone if it remains.

## Startup Check

1. Turn on Diagnostic Logging, restart and load a save.
2. Check CutContentWorld.log has a `published from the installed game` line for each enabled asset feature, plus `Installed the 3D seagull renderer`, `Installed the Kenwall climate paint` and `Installed the military base heat response`.
3. Any `skipped` line should name a loose override from another mod. Share the log if one names anything else.

## Live Settings

1. Turn on Diagnostic Logging in the Mods menu without restarting. Check CutContentWorld.log gains an `Applied saved settings` line and keeps the startup lines above it.
2. Near a coastal flock, toggle 3D Seagulls in the Mods menu and resume. Check the birds switch between 3D models and sprites at once.
