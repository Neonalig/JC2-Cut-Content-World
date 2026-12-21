# Cut Content World

Airport Crew restores two pilot models and two flight attendant models from the Steam archives. At Panau International Airport they use four existing civilian smart-object assignments.

Demonica Racer assigns Demonica Roadhog to one Titus ZJ in the stock Bandar Selekeh race loop. The three-dimensional model and the AI team run on the installed game resources. The ambient race continues to use its original course and spawn rules.


Challenge 32 adds a start flag and map icon at the original mission restart position. The race uses the shipped challenge script, vehicle, checkpoint route and mission registry entry.

3D Seagulls renders nearby ambient seagulls with the original rigid body and wing assets. The stock flock controller supplies position, direction and flap phase.

Roadhog Race adds a retail-style challenge, cch76, on the Bandar Selekeh circuit. It is composed from the Pulau Kait Speedrun (Challenge 48): a tyre stack and flag start beside a parked sports car, 19 rings with GPS arrows, the stock challenge timer and a mission record for the best time. Driving through the first ring starts the race and plays Demonica's introduction through the game's dialogue system, which shows its subtitle. Finishing plays her win line and failing plays a taunt.

Wildlife composes creatures.bin from a preset, over another mod's loose creatures.bin when one is installed, keeping its higher limits and ranges: Stock, Quiet, Lived In (default), Busy or Custom. The game has four creature kinds: five bird sprites (gulls, three small birds and a soaring bird), insect sprites, three 3D fish and a 3D scorpion. There are no mammal or bat models and no time-of-day rules, so birds and insects fly day and night.

| Preset | Birds | Insects | Fish | Scorpions | Spawn Speed | Range |
| --- | --- | --- | --- | --- | --- | --- |
| Stock | 64 | 32 | 128 | 2 | about 22 km/h | 100% |
| Quiet | 96 | 48 | 128 | 4 | 140 km/h | 100% |
| Lived In | 160 | 96 | 160 | 6 | 360 km/h | 130% |
| Busy | 256 | 160 | 256 | 10 | 720 km/h | 160% |

Stock wildlife reads as rare for three reasons. The bird and insect spawn rate is missing from the retail file, so new creatures stop appearing once the camera moves over 0.1 m a frame, about 22 km/h at 60 fps: none appear while driving, flying or gliding. Birds live only within 120 m of the camera, 240 m for the soaring bird, and insects within 12-18 m. Each spawn picks a random point on that sphere and keeps it only inside the type's height band, as little as 5-20 m above ground, so most attempts fail.

Spawn Speed sets the camera speed at which new birds and insects stop appearing, with fewer the closer you get to it. Range scales the bird, insect and fish distances. Every preset but Stock also applies floors: wider bird height bands, insects in every climate but arctic and up to 1000 m above the sea, the two unused insect sprites (a crane fly and a brimstone butterfly) and a scorpion every 20 s instead of 60 s. Gulls stay below 250 m above the sea, along coasts, rivers and lowland. Scorpions stay in the desert. With Diagnostic Logging on, CutContentWorld.log records what the preset resolves to and a census of nearby creatures every minute.

Colonel Merdeka restores the original name of Colonel Relutzu, preserved in Colonel Lee's biography. The option changes three text fields for the same colonel.

Kenwall Climate Paint applies to Cut Content Vehicles' Dynamic Paint. A Kenwall spawned in snow uses the military arctic palette and one in desert uses the desert palette, with a 15% swap. Elsewhere the truck keeps its grey and yellow palette. The climate comes from the stock climate map at the player's position.

Military Base Response applies to Cut Content Vehicles' Military Near Bases police response. When government heat rises from zero within Base Response Radius of one of the 86 military bases, the pursuit uses the heatspawn.bin custom1 group, which holds police and military responders. Elsewhere it uses the police government group. The choice holds until heat returns to zero. Base positions come from the JC2MapViewer settlement table (LGPL 2.1), via Panau Map Tools. `tools/military_bases.py` regenerates `src/MilitaryBases.inc`.

On startup the plugin checks the paperdoll registrations and composes each enabled asset from the player's local game archives.

## Build

Run the shared Vortex Extension build script for Cut Content World with the Steam game path. The package contains the ASI and settings descriptor. The plugin composes the stock registry, location bundles and text table from the installed game at startup.

Compatible loose spawn registries are composed locally, preserving their existing entries.

## Retail assets still under investigation

- **Cargo ship.** The wiki points to a small vessel in early footage at 6:15. The retail filename index and mesh search identified the released harbor freighters, desert wreck and drivable barges. The early vessel still needs a matching retail model and collision bundle. [Wiki reference](https://justcause.fandom.com/wiki/Cargo_ships_in_Panau) [Footage reference](https://www.youtube.com/watch?v=LRDp9eBZr6w&t=375s)
- **Faction missions.** Eleven mission fragments survive under `sequences\unknown` without retail mission registry entries. `f3m03` retains Mad General's Backyard props and dialogue, plus an intro reference with no matching sequence archive. `f3m01` references `placeholder.seq`. A safe restoration needs the original start, progression and cleanup events.
- **Kejahatan campaign.** Five race cinematics survive in the stock cutscene registry and sequence archives. The retail mission registry contains no Kejahatan campaign or start trigger for those cinematics. Roadhog Race uses Demonica's race lines without the campaign.
