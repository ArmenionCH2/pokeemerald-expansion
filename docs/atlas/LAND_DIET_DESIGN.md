# Land dietary design and runtime projection

All 126 active land species appear once, checked against the two active
habitat CSV catalogs. This is an authored ecology proposal, not an
official biology specification. The runtime table now projects berry,
leaf/seed and ambient land invertebrates into three bits; all species
retain berry compatibility. 18 accept all three foods, 42 berries and
invertebrates, 39 berries and leaves, and 27 berries alone. The first
available listed preference is the preferred current resource. The
21 land profiles used in the experimental predation helper remain
separate. Other categories below are deferred, not live foods.

Resource codes, in preference order:

- B berry/fruit, L leaves/seeds/roots, A algae/seaweed, P plankton,
  Q ambient benthic invertebrate, I ambient land invertebrate,
  H ambient small animal food, F ambient fish food.
- N nectar/sap, D detritus/fungi/root nutrients, M mineral,
  E light/ambient energy, C snow/ice, U unresolved. These six categories
  need future resource decisions; they do not introduce new runtime masks.
- H/F/I/Q denote abstract resources, not live Pokémon actors or consumption
  of another creature. The historical vision prefers plant-based competition;
  the newer handoff calls for predators/prey. The separate pilot decision
  contract does not implement hunting damage or creature consumption.
- An asterisk indicates related feeding evidence in the existing Pokédex
  source. Slash ordering and alternate foods remain design inference.

| Habitat | Provisional species preferences |
|---|---|
| Grassland | Zigzagoon B/L/I; Sentret B/L/I; Patrat L/B/I; Poochyena H/I/B; Buneary L/B; Skitty H/I/B; Pikachu B/L; Rattata L/B/I; Pidgey I/L/B; Hoppip E/L/B; Mareep L/B; Flaaffy L/B; Ampharos L/B |
| Jungle | Aipom B/L/I; Sewaddle L/B*; Venipede I/H*; Pansage B/L*; Tangela E/L/B; Kecleon I/B; Tropius E/B/L; Exeggcute E/L/B; Paras D/L/B; Bulbasaur E/L/B*; Pinsir N/L/B; Ivysaur E/L/B*; Parasect D/L/B*; Scyther I/H |
| Forest | Caterpie L/B*; Wurmple L/B*; Weedle L/B*; Pineco I/H*; Shroomish D/L/B*; Heracross N/B/L*; Leafeon E/L/B*; Ledyba I/N/B; Seedot D/B/L*; Butterfree N/B*; Oddish E/D/B*; Beedrill N/I/B; Gloom E/D/B; Vileplume E/D/B |
| Savanna | Litleo H/I/B; Blitzle L/B; Yungoos H/I/B; Girafarig L/B*; Doduo I/L/B; Tauros L/B; Pyroar H/I/B; Mankey B/L/I; Ekans H/I; Ponyta L/B; Arbok H/I; Primeape B/L/I; Rapidash L/B |
| Desert | Sandshrew I/L/B; Silicobra H/I/B; Trapinch I/H; Numel L/B; Cacnea E/D/B; Baltoy U; Diglett I/L/B; Cubone B/L/I; Dugtrio I/L/B; Vibrava I/H; Marowak B/L/I; Cacturne I/H* |
| Taiga | Teddiursa B/N/I*; Stantler L/B; Deerling L/B; Snover E/L/B; Ursaring B/H/I; Abomasnow E/L/B; Hoothoot I/H/B; Houndour H/I*; Noctowl H/I*; Vulpix H/I/B; Forretress I/H*; Ninetales H/I/B |
| Tundra | Swinub D/L/B*; Cubchoo F/H/B; Snorunt C/U; Snom C/U; Delibird F/Q/B; Sneasel H/I/B*; Bergmite C/U; Vanillite C/U; Piloswine D/L/B*; Glalie C/U; Glaceon H/I/B; Froslass U |
| Wetland | Azurill B/L/A; Wooper I/Q/F; Azumarill A/L/B; Croagunk I/H; Goomy D/L/B; Quagsire I/Q/F*; Mudkip I/Q/F; Psyduck Q/I/B; Poliwhirl I/Q/A; Marshtomp I/Q/F; Politoed I/Q/F; Swampert Q/F/I |
| Coast | Wingull F/Q/I; Krabby Q/A/I; Dwebble D/I/B; Binacle A/L*; Corsola P/A/Q; Pelipper F/Q*; Corphish Q/F*; Slowpoke Q/F*; Sandygast U; Crawdaunt Q/F/I; Slowbro Q/F*; Palossand U |
| Upland | Geodude M/U; Roggenrola M/U; Aron M/U; Nosepass M/I/H*; Machop B/L/I; Skarmory I/H; Larvitar M/U*; Makuhita B/L/I; Graveler M/U; Machoke B/L/I; Golem M/U; Machamp B/L/I |

Examples of supporting Pokédex text are Girafarig (gen 2 families),
Binacle (gen 6), Shroomish (gen 3), and Parasect (gen 1). Do not infer
food from elemental type. Before expanding active diet restrictions,
require actual terrain-compatible resources and fallback, same-site
arbitration, hunger/health/escape priority, food communication eligibility,
and visible plus detached regression tests. New roster milestones
need reviewed traits or an explicit compatibility fallback independently
of the existing graphics qualification gate.
