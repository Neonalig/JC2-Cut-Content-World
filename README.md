# Cut Content World

Airport Crew restores two pilot models and two flight attendant models from the Steam archives. At Panau International Airport they use four existing civilian smart-object assignments.

Demonica Racer assigns Demonica Roadhog to one Titus ZJ in the stock Bandar Selekeh race loop. The three-dimensional model and the AI team run on the installed game resources. The ambient race continues to use its original course and spawn rules.

Taxi Test puts an occupied Tuk-Tuk taxi in the first Bandar Selekeh racing slot. The test cab follows the stock route.

Challenge 32 adds a start flag and map icon at the original mission restart position. The race uses the shipped challenge script, vehicle, checkpoint route and mission registry entry.

3D Seagulls renders nearby ambient seagulls with the original rigid body and wing assets. The stock flock controller supplies position, direction and flap phase.

Demonica Intro plays the stock race introduction from the installed dialogue bank at Bandar Selekeh. Asset Composition routes the clip through the mission dialogue mix.

Colonel Merdeka restores the English name preserved in Colonel Lee's biography. The option changes three text fields for the same colonel.

On startup the plugin checks the paperdoll registrations and composes each enabled asset from the player's local game archives.

## Build

Run Build-Preview.ps1 with the Steam game directory as Game, the exact Enhanced Edition spawn settings file as EnhancedSpawnSettings, and the Win32 zlib static-md package directory as Zlib. The build uses MSVC for Win32, PowerShell 7, Python and Node.js. Use Schema to optionally validate against a local FOMOD 5 XML schema.

The build checks both input registries, the two location bundles, and the text table against their baselines. It verifies that only the new registry references, airport assignments, one driver model, and three English name fields differ.

The built-in Improved AI option targets the Enhanced Edition registry listed in INSTALL.md. For a different registry, run the build with that file and select Improved AI in the resulting local package.
