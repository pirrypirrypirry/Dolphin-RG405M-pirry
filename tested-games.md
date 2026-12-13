# Tested games — speed and frame times

Measured on the Anbernic RG405M (GammaOS, CPU fixed at 2.0 GHz, GPU governor `performance`) with Dolphin-RG405M-pirry 1.0.1 and the configs from the release package: Vulkan, native resolution, each game at its own refresh rate (PAL 50 Hz unless the game INI sets 60 Hz). Every game was measured by replaying recorded inputs from a savestate for about one minute.

**125 games tested.**

- **Speed** — emulation speed in percent of real hardware (100 % = full speed).
- **Frames/s** — new frames the game itself draws per second / the rate the game aims for (many games run at 30 or 25; `var.` = the game changes its rate).
- **Frame time** — time between two new frames in ms: median / 99th percentile / worst single frame. A single high worst value is often a loading pause or a scene change.
- `*` first run after installing the build (shader cache still being filled) — later runs are the same or smoother.
- `†` measured with the previous test build (same code, 28 Nov 2026).

| Game | ID | Speed | Frames/s | Frame time ms (median / 99 % / worst) |
|---|---|---:|---:|---:|
| 007 - Everything or Nothing | GEND69 | 100.1 %* | 23.7 / 25 | 40.0 / 65.1 / 84 |
| 007 - Nightfire | GO7D69 | 100.2 % | 38.8 / var. | 20.3 / 44.4 / 180 |
| 1080 Avalanche | GTEP01 | 99.9 % | 59.9 / 60 | 16.7 / 18.5 / 30 |
| Aggressive Inline | GILP51 | 100.0 %* | 50.0 / 50 | 20.0 / 23.7 / 34 |
| Baten Kaitos - Eternal Wings and the Lost Ocean | GKBPAF | 100.0 %* | 24.5 / var. | 40.0 / 60.2 / 344 |
| Baten Kaitos Origins | GK4E01 | 99.9 %* | 29.9 / 30 | 33.4 / 39.3 / 86 |
| Batman - Dark Tomorrow | GBMP7F | 99.6 %* | 49.8 / 50 | 20.0 / 21.1 / 127 |
| Batman - Rise of Sin Tzu | GUZP41 | 100.0 %* | 25.0 / 25 | 40.0 / 46.3 / 105 |
| Batman - Vengeance | GBVP41 | 99.8 %* | 49.9 / 50 | 20.0 / 24.5 / 94 |
| Batman Begins | GINX69 | 100.0 %* | 25.0 / 25 | 40.0 / 42.0 / 67 |
| Battalion Wars | G8WP01 | 100.0 %* | 24.7 / 25 | 40.0 / 68.2 / 81 |
| Beach Spikers - Virtua Beach Volleyball | GBSP8P | 94.7 %* | 56.9 / 60 | 17.1 / 25.4 / 50 |
| Beyblade VForce - Super Tournament Battle | GBTP70 | 99.9 %* | 50.0 / 50 | 20.0 / 25.7 / 76 |
| Beyond Good & Evil | GGEX41 | 99.1 %* | 49.5 / 50 | 20.0 / 24.7 / 43 |
| Big Air Freestyle | GMRP70 | 100.0 %* | 25.0 / 25 | 40.0 / 41.2 / 58 |
| Billy Hatcher and the Giant Egg | GEZP8P | 99.9 %* | 59.9 / 60 | 16.7 / 20.0 / 56 |
| Blood Omen 2 - The Legacy of Kain Series | GO2D4F | 100.0 %* | 50.0 / 50 | 20.0 / 23.3 / 33 |
| Bloody Roar - Primal Fury | GBLP52 | 100.1 % | 50.0 / 50 | 20.0 / 24.3 / 53 |
| Burnout 2 - Point of Impact | GB4P51 | 99.9 %* | 49.9 / 50 | 20.0 / 24.9 / 54 |
| Cel Damage | GCLP69 | 100.0 %* | 30.0 / 30 | 39.4 / 41.8 / 55 |
| Chibi-Robo! Plug into Adventure! | GGTE01 | 99.0 %* | 29.7 / 30 | 33.4 / 46.6 / 361 |
| Custom Robo | GXCE01 | 99.9 %* | 59.9 / 60 | 16.7 / 17.7 / 36 |
| Darkened Skye | GDQP6S | 99.9 %* | 58.4 / 60 | 16.7 / 19.0 / 1128 |
| Def Jam - Vendetta | GDTP69 | 100.0 %* | 50.0 / 50 | 20.0 / 21.3 / 27 |
| Digimon Rumble Arena 2 | GD6P70 | 100.0 %* | 50.0 / 50 | 20.0 / 22.1 / 30 |
| Dinotopia - The Sunstone Odyssey | GD4E6S | 99.9 %* | 30.0 / 30 | 33.4 / 34.9 / 50 |
| Disney-Pixar Die Unglaublichen | GICD78 | 100.0 %* | 25.0 / 25 | 40.0 / 42.7 / 62 |
| Disney-Pixar Monsters, Inc. - Scream Arena | GMNP78 | 100.0 %* | 47.6 / 50 | 20.0 / 42.9 / 65 |
| Donkey Kong Jungle Beat | GYBP01 | 99.9 %* | 59.9 / 60 | 16.7 / 19.8 / 33 |
| Doshin the Giant | GKDP01 | 100.0 %* | 49.3 / 50 | 20.0 / 21.4 / 660 |
| Drome Racers | GD9P69 | 99.9 %* | 25.0 / 25 | 33.6 / 51.7 / 52 |
| Eternal Darkness - Sanity's Requiem | GEDP01 | 99.9 % | 57.4 / 60 | 16.7 / 26.7 / 1610 |
| F-Zero GX | GFZP01 | 99.5 %* | 49.7 / 50 | 20.0 / 27.2 / 35 |
| Final Fantasy Crystal Chronicles | GCCP01 | 99.6 %* | 24.9 / 25 | 40.0 / 54.7 / 81 |
| Fire Emblem - Path of Radiance | GFEP01 | 99.7 %* | 58.9 / 60 | 16.7 / 22.0 / 367 |
| FireBlade | GFBP5D | 99.7 %* | 24.9 / 25 | 40.0 / 40.3 / 137 |
| Freekstyle | GFKP69 | 100.0 %* | 50.0 / 50 | 20.0 / 22.2 / 37 |
| Geist | GITP01 | 98.8 % | 53.7 / var. | 16.7 / 33.9 / 1012 |
| Gladius | GLSD64 | 100.0 %* | 50.0 / 50 | 20.0 / 21.6 / 52 |
| Godzilla - Destroy All Monsters Melee | GZDP70 | 99.7 % | 49.1 / 50 | 20.0 / 38.9 / 109 |
| Herr der Ringe, Der - Das dritte Zeitalter | G3AD69 | 100.0 %* | 50.0 / 50 | 20.0 / 30.0 / 95 |
| Herr der Ringe, Der - Die Rueckkehr des Koenigs | GKLD69 | 100.0 %* | 31.2 / 30 | 39.4 / 60.7 / 69 |
| Herr der Ringe, Der - Die zwei Tuerme | GLOD69 | 100.1 %* | 49.4 / 50 | 20.0 / 35.5 / 46 |
| Hulk | GHKD7D | 100.0 % | 33.7 / var. | 20.2 / 60.2 / 310 |
| Hunter - The Reckoning | GHNX71 | 100.0 %* | 46.8 / var. | 20.0 / 40.7 / 46 |
| Kelly Slater's Pro Surfer | GKSX52 | 99.9 %* | 59.5 / 60 | 16.7 / 24.3 / 52 |
| Killer7 | GK7P08 | 99.8 %* | 29.9 / 30 | 33.4 / 41.5 / 72 |
| Kirby Air Ride | GKYP01 | 99.9 %* | 59.9 / 60 | 16.7 / 22.1 / 49 |
| Legend of Zelda, The - Four Swords Adventures | G4SP01 | 99.9 %* | 59.9 / 60 | 16.7 / 20.1 / 47 |
| Legend of Zelda, The - The Wind Waker | GZLP01 | 100.1 %* | 29.9 / 30 | 39.7 / 47.4 / 76 |
| Legend of Zelda, The - Twilight Princess | GZ2P01 | 100.0 %* | 29.7 / 30 | 39.3 / 53.0 / 116 |
| LEGO Star Wars - The Video Game | GL5X4F | 100.0 %* | 50.0 / 50 | 20.0 / 22.6 / 34 |
| LEGO Star Wars II - The Original Trilogy | GL7P64 | 99.9 %* | 59.9 / 60 | 16.7 / 17.9 / 33 |
| Lost Kingdoms | GRNP52 | 99.9 %* | 59.9 / 60 | 16.7 / 17.9 / 22 |
| Lost Kingdoms II | GR2P52 | 100.0 %* | 25.0 / 25 | 40.0 / 40.2 / 48 |
| Luigi's Mansion | GLMP01 | 99.7 %* | 29.9 / 30 | 39.4 / 46.7 / 103 |
| Mario Golf - Toadstool Tour | GFTP01 | 100.1 % | 49.5 / 50 | 20.0 / 21.6 / 494 |
| Mario Kart - Double Dash!! | GM4P01 | 100.0 %† | 50.0 / 50 | – / 23.4 / 50 |
| Mario Power Tennis | GOMP01 | 100.1 %* | 60.1 / 60 | 16.7 / 20.0 / 31 |
| Mega Man X - Command Mission | GXRP08 | 100.0 %* | 50.0 / 50 | 20.0 / 24.7 / 58 |
| Metal Gear Solid - The Twin Snakes | GGSPA4 | 100.0 %* | 48.5 / 50 | 20.0 / 40.1 / 42 |
| Metroid Prime | GM8P01 | 99.9 % | 49.6 / 50 | 20.0 / 27.6 / 184 |
| Metroid Prime 2 - Echoes | G2MP01 | 99.9 % | 59.4 / 60 | 16.6 / 22.6 / 92 |
| Naruto - Clash of Ninja 2 | GNUEDA | 99.5 %† | 59.8 / 60 | – / 19.4 / 26 |
| NBA Courtside 2002 | GNBP01 | 100.1 %* | 49.7 / 50 | 20.0 / 35.4 / 46 |
| Need for Speed - Most Wanted | GOWD69 | 99.5 %* | 31.3 / var. | 34.9 / 54.7 / 391 |
| Need for Speed - Underground 2 | GUGD69 | 100.1 %* | 33.4 / var. | 31.6 / 50.5 / 112 |
| Nickelodeon SpongeBob Schwammkopf - Der Film | GGVD78 | 100.0 %* | 49.6 / 50 | 20.0 / 22.6 / 541 |
| P.N. 03 | GPNP08 | 99.5 %* | 29.8 / 30 | 34.6 / 58.5 / 93 |
| Paper Mario - The Thousand-Year Door | G8MP01 | 99.9 %* | 58.5 / 60 | 16.7 / 21.8 / 756 |
| Pikmin | GPIP01 | 100.0 %* | 25.0 / 25 | 40.0 / 44.9 / 60 |
| Pikmin 2 | GPVP01 | 99.9 %* | 30.0 / 30 | 33.4 / 34.2 / 70 |
| Pokemon Channel | GPAP01 | 99.9 %* | 57.8 / 60 | 16.7 / 33.4 / 55 |
| Pokemon Colosseum | GC6P01 | 99.9 %* | 30.0 / 30 | 33.4 / 50.7 / 56 |
| Pokemon XD - Gale of Darkness | GXXP01 | 99.9 %* | 29.8 / 30 | 33.4 / 49.3 / 353 |
| Pokemon XG - Next Gen v1.2.1-3 | GXXE01 | 99.9 %* | 30.0 / 30 | 33.4 / 40.5 / 89 |
| Prince of Persia - The Sands of Time | GPTP41 | 100.0 %* | 25.0 / 25 | 40.0 / 40.3 / 46 |
| Rampage - Total Destruction | GXNE5D | 99.9 %* | 30.0 / 30 | 33.4 / 50.0 / 99 |
| Rave Master | GRVEA4 | 99.9 %* | 59.9 / 60 | 16.7 / 18.4 / 25 |
| Rayman 3 - Hoodlum Havoc | GRHP41 | 100.0 %* | 49.9 / 50 | 20.0 / 23.6 / 41 |
| Rayman Arena | GRYE41 | 99.9 %* | 59.9 / 60 | 16.7 / 18.6 / 40 |
| Resident Evil | GBIP08 | 99.9 %* | 27.9 / var. | 33.4 / 40.4 / 736 |
| Resident Evil Zero | GBZP08 | 99.9 %* | 36.4 / var. | 32.0 / 42.5 / 1433 |
| Samurai Jack - The Shadow of Aku | GJCP8P | 100.1 %* | 50.1 / 50 | 20.0 / 22.3 / 55 |
| Serious Sam - Next Encounter | G3BP9G | 99.5 %* | 49.7 / 50 | 20.0 / 25.7 / 165 |
| Shadow the Hedgehog | GUPP8P | 100.8 %* | 49.7 / 50 | 20.2 / 38.3 / 61 |
| Simpsons, The - Hit & Run | GHQP7D | 100.0 %* | 50.0 / 50 | 20.0 / 24.0 / 52 |
| Skies of Arcadia Legends | GEAP8P | 100.0 %* | 24.6 / 25 | 40.0 / 49.1 / 347 |
| Smuggler's Run - Warzones | GSRP7S | 100.0 %* | 49.9 / 50 | 20.0 / 22.9 / 43 |
| Sonic Heroes | G9SE8P | 99.1 %* | 59.4 / 60 | 16.7 / 20.5 / 485 |
| Soulcalibur II | GRSPAF | 99.9 %* | 56.9 / 60 | 16.6 / 39.3 / 73 |
| Spartan - Total Warrior | GWAD8P | 99.9 %* | 59.9 / 60 | 16.7 / 18.0 / 49 |
| Spider-Man 2 | GK2D52 | 99.2 %* | 24.3 / 25 | 40.0 / 65.0 / 312 |
| Star Fox - Assault | GF7P01 | 100.0 %* | 50.0 / 50 | 20.0 / 23.1 / 28 |
| Star Fox Adventures | GSAP01 | 99.9 % | 59.9 / 60 | 16.7 / 17.5 / 22 |
| Star Wars - Bounty Hunter | GBWD64 | 100.0 %* | 50.0 / 50 | 20.0 / 22.9 / 32 |
| Star Wars - Jedi Knight II - Jedi Outcast | GJKD52 | 100.0 % | 48.8 / var. | 20.0 / 40.1 / 205 |
| Star Wars - Rogue Squadron II - Rogue Leader | GSWD64 | 99.9 % | 49.6 / 50 | 20.0 / 28.1 / 125 |
| Star Wars - Rogue Squadron III - Rebel Strike | GLRD64 | 86.9 % | 43.4 / 50 | 21.5 / 50.0 / 149 |
| Super Mario Strikers | G4QE01 | 99.9 %* | 59.2 / 60 | 16.7 / 32.9 / 43 |
| Super Mario Sunshine | GMSP01 | 99.9 % | 30.0 / 30 | 33.4 / 36.9 / 43 |
| Super Monkey Ball | GMBP8P | 100.0 %* | 49.8 / 50 | 20.0 / 22.1 / 188 |
| Super Monkey Ball 2 | GM2P8P | 100.0 %* | 50.0 / 50 | 20.0 / 24.6 / 50 |
| Super Smash Bros. Melee | GALP01 | 100.0 %* | 50.0 / 50 | 20.0 / 22.9 / 41 |
| Superman - Shadow of Apokolips | GSUP70 | 100.0 %* | 25.0 / 25 | 40.0 / 42.3 / 46 |
| Tales of Symphonia | GQSDAF | 99.9 %* | 47.8 / 50 | 20.0 / 26.4 / 1495 |
| Teen Titans | G6TE5G | 99.9 %* | 59.9 / 60 | 16.7 / 19.9 / 77 |
| TimeSplitters - Future Perfect | G3FD69 | 98.8 %* | 59.2 / 60 | 16.7 / 24.3 / 109 |
| Tony Hawk's Pro Skater 3 | GT3D52 | 100.0 %* | 50.0 / 50 | 20.0 / 21.0 / 40 |
| Tube Slider - The Championship of Future Formula | GTUE8G | 99.9 %* | 60.0 / 60 | 16.7 / 17.7 / 29 |
| Turok - Evolution | GTKD51 | 99.5 %* | 49.7 / 50 | 20.0 / 26.7 / 75 |
| Ultimate Muscle - Legends vs. New Generation | GKNEB2 | 99.9 %* | 59.5 / 60 | 16.7 / 19.0 / 84 |
| Vexx | GJXP51 | 100.0 %* | 49.6 / 50 | 20.0 / 30.6 / 70 |
| Viewtiful Joe | GVJP08 | 100.0 %* | 50.0 / 50 | 20.0 / 21.6 / 26 |
| Viewtiful Joe - Red Hot Rumble | GVCP08 | 99.9 %* | 59.8 / 60 | 16.7 / 18.8 / 33 |
| Viewtiful Joe 2 | G2VP08 | 99.9 %† | 59.8 / 60 | – / 18.8 / 92 |
| Virtua Striker 3 Ver. 2002 | GVSP8P | 71.0 %* | 42.6 / 60 | 23.8 / 32.7 / 48 |
| Wario World | GWWP01 | 100.0 %* | 50.0 / 50 | 20.0 / 25.3 / 38 |
| Wave Race - Blue Storm | GWRP01 | 99.9 %* | 25.0 / 25 | 40.0 / 41.8 / 125 |
| WWE Day of Reckoning | GWPP78 | 91.2 % | 33.1 / var. | 28.9 / 42.9 / 54 |
| WWE WrestleMania XIX | GW9P78 | 99.4 %* | 49.6 / 50 | 20.0 / 27.1 / 332 |
| X-Men Legends | GXLX52 | 100.0 %* | 47.9 / 50 | 20.0 / 41.2 / 112 |
| XGIII - Extreme G Racing | G3EP51 | 100.0 %* | 50.0 / 50 | 20.0 / 22.1 / 28 |
| Zatch Bell! Mamodo Battles | GYKEB2 | 99.9 %* | 59.9 / 60 | 16.7 / 17.6 / 23 |
| Zoids - Battle Legends | GZSE70 | 99.9 %* | 24.6 / 25 | 49.7 / 55.1 / 100 |
