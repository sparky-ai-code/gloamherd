# Gloamherd

A first-person creature ranch for Windows. Tame sweet round creatures, build them pens, sell their rubies, explore twenty-four lands and the sea between them, and be home before the gloom.

![Four landmarks to climb](pictures/landmarks.jpg)

## Play

Download `Gloamherd.exe` from the [latest release](../../releases/latest) and open it. There is nothing to install. The game saves next to the program, so keep it in a folder of its own. Windows may warn about an unknown publisher, because the program is not signed.

It needs Windows 10 or 11 and a graphics chip with OpenGL 4.3.

| Key | Does |
| --- | --- |
| W A S D, Shift, Space | Walk, run or swim fast, jump or swim up |
| Ctrl | Dive |
| W into rock | Climb, as long as your stamina lasts |
| Left mouse | Blow out what the chosen slot holds, or shoot sparks |
| Right mouse | Suck things into the bag |
| E | Use, open, chop, mine, hammer |
| 1 to 4, 6 and 7 | Bag slots. 5 is the sparks |
| B, M | Creature book, map |

You can change the keys in the settings.


## Worlds and playing together

Keep as many worlds as you like. When you create one, choose **Just me** or **Friends can join**.

While you play a world that friends can join, it shows up by itself under **Join a friend** in every copy of the game on the same network, and one click gets them in. Up to eight can play. Coins, pens, creatures, machines and the map belong to everybody; each player has a bag of their own, and gets it back on the next visit. The night passes once everybody is in bed. Windows may ask once whether the game may use your network; allow it on private networks, or friends will not find you.

![Another player at the ranch](pictures/playing_together.jpg)

## What is in it

- 82 creatures with their own food, behaviour and gift. 28 of them only exist by combining two others.
- 24 lands with their own weather, dangers and boss. Ten make up the first island, and thirteen more lie in a ring around it, across the sea: coral, candy, savanna, jungle, bones, dragon fire, fallen stars, northern lights, pumpkins, clockwork, autumn, bamboo and salt mirrors. The last one opens when every other boss is beaten.
- 18 of the lands are locked. A keeper stands on the road into each, and mist lies along the border until you beat it. Every land also has a treasure grove that only opens for whoever beats the boss of that land.
- Every land has its own ground, trees and a great landmark to climb. Any cliff or boulder can be climbed.
- A sea to dive in, with coral, kelp, wrecks and treasure. Ten creatures live down there. They need a water pen with its own upgrades, and food from the sea floor.
- Deep caves under the sea, three of them with a boss inside. Mind your air: you can drown.
- Three boats to build at the workbench. Friends can ride along.
- 45 bosses with their own ways to fight. Each drops one thing nobody else drops, with a power of its own.
- Upgrades change how things look: horn, gloves, boots, pens, machines and houses go from copper to opal, and every shop shows a picture of the next step.
- A jetpack. It costs 100,000 coins, and everybody in the world gets one.
- A house you can walk around in, with storage, a bedroom for every player and room to grow wider and taller. Every two players share a house.
- Pens, gardens, breeding, upgrades, sixteen fields to buy and a day and night cycle. If you die, you lose what you carried.
- Machines you build with your own hands: gather raw materials, saw, twist, stir, melt and hammer them into parts, then nail the parts together.

![Coral, kelp, a water pen and a boss in a cave](pictures/the_sea.jpg)

![The keeper of a locked land](pictures/keeper.jpg)

![What the bosses drop](pictures/boss_drops.jpg)

![New creatures](pictures/new_creatures.jpg)
![Workbench and machines](pictures/workbench_and_machines.jpg)

## Build

C++20 and OpenGL 4.3, with no engine, no libraries and no asset files. Models, textures, sound and the world are generated when the game starts.

With [MinGW-w64](https://www.mingw-w64.org/):

```
mingw32-make -j
```

| File | Holds |
| --- | --- |
| `src/data.h` | Every tunable: creatures, recipes, foods, lands, bosses, prices, parts, machines |
| `src/game.cpp`, `src/lings.cpp` | The rules, and one behaviour per creature |
| `src/craft.cpp`, `src/workshop.cpp` | Gathering, hand games, machines, and their screens |
| `src/house.cpp`, `src/home.cpp` | The houses, their furniture, beds and storage |
| `src/locks.cpp`, `src/relics.cpp` | Locked lands, keepers, treasure groves and what the bosses drop |
| `src/lands.cpp`, `src/climbs.cpp`, `src/solids.cpp` | The shape of each land, its landmark, and what you can stand on |
| `src/sea.cpp`, `src/tide.cpp`, `src/depths.cpp`, `src/boat.cpp` | The sea floor, sea creatures and water pens, caves and their bosses, boats |
| `src/fights.cpp`, `src/rigs.cpp` | How bosses fight, and how their bodies move |
| `src/keys.cpp` | The keys you can change |
| `src/gear.cpp` | The horn, clothes and the pictures of upgrades |
| `src/world.cpp` | Terrain, lands, roads and where things stand |
| `src/mesh.cpp`, `src/models2.cpp` to `src/models6.cpp`, `src/textures.cpp` | Generated models and ground textures |
| `src/shaders.h`, `src/render.cpp` | Shaders and renderer |
| `src/ui.cpp`, `src/hud.cpp` | Interface |
| `src/audio.cpp` | Synthesised sound and music |

## Test

The game plays scripts from `tests/` without a window. These need bash and, for pictures, Python with Pillow.

- `tools/test.sh` runs the rules: taming, machines, dangers, every boss.
- `tools/look.sh lk_mach` takes the pictures a script asks for.
- `tools/compare.sh old.exe` renders the same places with two builds and measures how far the pictures differ.
- `tools/ab.sh old.exe` compares the speed of two builds.
- The script command `profile` prints how long each drawing pass takes.
