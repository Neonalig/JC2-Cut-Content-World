# Cut Content World

Airport Crew restores two pilot models and two flight attendant models from the Steam archives. At Panau International Airport they use four existing civilian smart-object assignments.

Demonica Racer assigns Demonica Roadhog to one Titus ZJ in the stock Bandar Selekeh race loop. The three-dimensional model and the AI team run on the installed game resources. The ambient race continues to use its original course and spawn rules.


Challenge 32 adds a start flag and map icon at the original mission restart position. The race uses the shipped challenge script, vehicle, checkpoint route and mission registry entry.

3D Seagulls renders nearby ambient seagulls with the original rigid body and wing assets. The stock flock controller supplies position, direction and flap phase.

Roadhog Race adds a retail-style challenge, cch76, on the Bandar Selekeh circuit. It is composed from the Pulau Kait Speedrun (Challenge 48): a tyre stack and flag start beside a parked sports car, 19 rings with GPS arrows, the stock challenge timer and a mission record for the best time. Driving through the first ring starts the race and plays Demonica's introduction through the game's dialogue system, which shows its subtitle. Finishing plays her win line and failing plays a taunt.

Wildlife raises the creature limits in creatures.bin: 96 birds instead of 64, 48 insects instead of 32 and 4 scorpions instead of 2. Each bird type gets its own flock size, cruise height, speed and turn rate. The retail archives hold no other animal models, so no new species are added.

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
