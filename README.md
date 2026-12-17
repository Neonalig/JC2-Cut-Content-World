# Cut Content World

Airport Crew restores two pilot models and two flight attendant models from the Steam archives. At Panau International Airport they use four existing civilian smart-object assignments.

On startup the plugin verifies the installed paperdoll registrations and composes the Panau International Airport interior from the player's local game archive. The preview contains the plugin and the two spawn registry options. Cut character models and airport resources come from the installed game.

## Build

Run Build-Preview.ps1 with the Steam game directory as Game, the exact Enhanced Edition spawn settings file as EnhancedSpawnSettings, and the Win32 zlib static-md package directory as Zlib. The build uses MSVC for Win32, PowerShell 7, Python and Node.js. Use Schema to optionally validate against a local FOMOD 5 XML schema.

The build verifies an unmodified copy of each input registry after reversing the four additions. It also checks that reversing the four paperdoll references yields the original airport interior and compares every other SARC member with the original.

The built-in Improved AI option targets the Enhanced Edition registry listed in INSTALL.md. For a different registry, run the build with that file and select Improved AI in the resulting local package.
