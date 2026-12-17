# Cut Content World

Airport Crew restores two pilot models and two flight attendant models from the Steam archives. At Panau International Airport they use four existing civilian smart-object assignments.

Demonica Racer assigns Demonica Roadhog to one Titus ZJ in the stock Bandar Selekeh race loop. The three-dimensional model and the AI team run on the installed game resources. The ambient race continues to use its original course and spawn rules.


Challenge 32 adds a start flag and map icon at the original mission restart position. The race uses the shipped challenge script, vehicle, checkpoint route and mission registry entry.

3D Seagulls renders nearby ambient seagulls with the original rigid body and wing assets. The stock flock controller supplies position, direction and flap phase.

Demonica introduces the Motor Club once per session on your first visit on foot to the Bandar Selekeh track in free roam without active heat. Caution is fine. Asset Composition routes the clip through the mission dialogue mix.

Colonel Merdeka restores the English name preserved in Colonel Lee's biography. The option changes three text fields for the same colonel.

On startup the plugin checks the paperdoll registrations and composes each enabled asset from the player's local game archives.

## Build

Run Build-Preview.ps1 with the Steam game directory as Game, the exact Enhanced Edition spawn settings file as EnhancedSpawnSettings, and the Win32 zlib static-md package directory as Zlib. The build uses MSVC for Win32, PowerShell 7, Python and Node.js. Use Schema to optionally validate against a local FOMOD 5 XML schema.

The build checks both input registries, the two location bundles, and the text table against their baselines. It verifies that only the new registry references, airport assignments, one driver model, and three English name fields differ.

The built-in Improved AI option targets the Enhanced Edition registry listed in INSTALL.md. For a different registry, run the build with that file and select Improved AI in the resulting local package.

## Retail assets still under investigation

- **Cargo ship.** The wiki points to a small vessel in early footage at 6:15. The retail filename index and mesh search identified the released harbor freighters, desert wreck and drivable barges. The early vessel still needs a matching retail model and collision bundle. [Wiki reference](https://justcause.fandom.com/wiki/Cargo_ships_in_Panau) [Footage reference](https://www.youtube.com/watch?v=LRDp9eBZr6w&t=375s)
- **Faction missions.** Eleven mission fragments survive under `sequences\unknown` without retail mission registry entries. `f3m03` retains Mad General's Backyard props and dialogue, plus an intro reference with no matching sequence archive. `f3m01` references `placeholder.seq`. A safe restoration needs the original start, progression and cleanup events.
- **Kejahatan campaign.** Five race cinematics survive in the stock cutscene registry and sequence archives. The retail mission registry contains no Kejahatan campaign or start trigger for those cinematics. The ambient race and Demonica's voiced introduction have separate options above.

## Motor Club Time Trial

Select Motor Club Time Trial under Race Dialogue or set DemonicaIntro=2. Requires Asset Composition 0.7.24 or later. Drive onto the Bandar Selekeh circuit near X9159 Y11700 in free roam. Press Ctrl+F8 to start or cancel. Follow the circuit in either direction and return to your starting section. Leaving the road for 3.5 seconds, skipping sections or changing cars ends the run.

The time trial uses the original AI path and Demonica's localized race recordings. The new time limits start at 180 seconds and fall by 15 seconds per win to 120 seconds. Progress lasts for the current session. The trial awards no money or campaign progress.

Test a complete lap, a shortcut, a timeout and a second lap after winning. Check for start, result and failure lines when the dialogue channel is free.
