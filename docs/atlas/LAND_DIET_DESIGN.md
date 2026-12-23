# Land dietary design and runtime projection

All 126 active land species appear once, checked against the two active
habitat CSV catalogs. This is an authored ecology proposal, not an
official biology specification. The runtime table now projects berry,
leaf/seed and ambient land invertebrates into three bits; all species
retain berry compatibility. 18 accept all three foods, 42 berries and
invertebrates, 39 berries and leaves, and 27 berries alone. The first
available listed preference is the preferred current resource. The
21 land profiles formerly associated with the historical predation
helper remain distinct from runtime masks. Other categories below are
deferred environmental-resource hypotheses, not live foods.

Resource codes, in preference order:

- B berry/fruit, L leaves/seeds/roots, A algae/seaweed, P plankton,
  Q ambient benthic invertebrate, I ambient land invertebrate.
- N nectar/sap, D detritus/fungi/root nutrients, M mineral,
  E light/ambient energy, C snow/ice, U unresolved. These six categories
  need future resource decisions; they do not introduce new runtime masks.
- I/Q denote abstract, non-Pokémon environmental invertebrate resources.
  Historical animal/fish food placeholders (H/F) are retired from authored
  preferences below. The current policy explicitly forbids Pokémon
  consumption, including fainted actors. Rivalry, territoriality and fear
  are separate from food. Existing live food masks are unchanged.
- An asterisk indicates related feeding evidence in the existing Pokédex
  source. Slash ordering and alternate foods remain design inference.

| Habitat | Provisional species preferences |
|---|---|
| Grassland | Zigzagoon B/L/I; Sentret B/L/I; Patrat L/B/I; Poochyena I/B; Buneary L/B; Skitty I/B; Pikachu B/L; Rattata L/B/I; Pidgey I/L/B; Hoppip E/L/B; Mareep L/B; Flaaffy L/B; Ampharos L/B |
| Jungle | Aipom B/L/I; Sewaddle L/B*; Venipede I; Pansage B/L*; Tangela E/L/B; Kecleon I/B; Tropius E/B/L; Exeggcute E/L/B; Paras D/L/B; Bulbasaur E/L/B*; Pinsir N/L/B; Ivysaur E/L/B*; Parasect D/L/B*; Scyther I |
| Forest | Caterpie L/B*; Wurmple L/B*; Weedle L/B*; Pineco I; Shroomish D/L/B*; Heracross N/B/L*; Leafeon E/L/B*; Ledyba I/N/B; Seedot D/B/L*; Butterfree N/B*; Oddish E/D/B*; Beedrill N/I/B; Gloom E/D/B; Vileplume E/D/B |
| Savanna | Litleo I/B; Blitzle L/B; Yungoos I/B; Girafarig L/B*; Doduo I/L/B; Tauros L/B; Pyroar I/B; Mankey B/L/I; Ekans I; Ponyta L/B; Arbok I; Primeape B/L/I; Rapidash L/B |
| Desert | Sandshrew I/L/B; Silicobra I/B; Trapinch I; Numel L/B; Cacnea E/D/B; Baltoy U; Diglett I/L/B; Cubone B/L/I; Dugtrio I/L/B; Vibrava I; Marowak B/L/I; Cacturne I |
| Taiga | Teddiursa B/N/I*; Stantler L/B; Deerling L/B; Snover E/L/B; Ursaring B/I; Abomasnow E/L/B; Hoothoot I/B; Houndour I*; Noctowl I*; Vulpix I/B; Forretress I; Ninetales I/B |
| Tundra | Swinub D/L/B*; Cubchoo B; Snorunt C/U; Snom C/U; Delibird Q/B; Sneasel I/B*; Bergmite C/U; Vanillite C/U; Piloswine D/L/B*; Glalie C/U; Glaceon I/B; Froslass U |
| Wetland | Azurill B/L/A; Wooper I/Q; Azumarill A/L/B; Croagunk I; Goomy D/L/B; Quagsire I/Q; Mudkip I/Q; Psyduck Q/I/B; Poliwhirl I/Q/A; Marshtomp I/Q; Politoed I/Q; Swampert Q/I |
| Coast | Wingull Q/I; Krabby Q/A/I; Dwebble D/I/B; Binacle A/L*; Corsola P/A/Q; Pelipper Q*; Corphish Q; Slowpoke Q; Sandygast U; Crawdaunt Q/I; Slowbro Q; Palossand U |
| Upland | Geodude M/U; Roggenrola M/U; Aron M/U; Nosepass M/I; Machop B/L/I; Skarmory I; Larvitar M/U*; Makuhita B/L/I; Graveler M/U; Machoke B/L/I; Golem M/U; Machamp B/L/I |

Examples of supporting Pokédex text are Girafarig (gen 2 families),
Binacle (gen 6), Shroomish (gen 3), and Parasect (gen 1). Do not infer
food from elemental type. Before expanding active diet restrictions,
require actual terrain-compatible resources and fallback, same-site
arbitration, hunger/health/escape priority, food communication eligibility,
and visible plus detached regression tests. New roster milestones
need reviewed traits or an explicit compatibility fallback independently
of the existing graphics qualification gate.
