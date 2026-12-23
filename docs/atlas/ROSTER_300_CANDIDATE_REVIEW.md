# Next land roster candidates: 150 to 300

Historical static review of published master 70e955ed, before activation.
This table is the original proposal. The existing candidate audit accepted these
150 unique default species together with the 62 previously qualified
additions and excluded the original 64 land and 24 aquatic species.
Production remained 150 at the time of the review. See
[the 300-species rollout receipts](REGIONAL_SPECIES.md#150--300-terrestrial-biodiversity-expansion)
for the subsequent implementation and qualification.

Each cell lists two common, then uncommon, rare, and very rare candidates
in that order. Habitat assignments are design recommendations, not
claims about canonical ecology.

| Habitat | 151–200 | 201–250 | 251–300 |
|---|---|---|---|
| Grassland | Taillow, Fletchling / Skiploom / Jumpluff / Raichu | Bunnelby, Lillipup / Herdier / Diggersby / Stoutland | Skwovet, Wooloo / Dubwool / Linoone / Fletchinder |
| Jungle | Treecko, Venonat / Grovyle / Venomoth / Sceptile | Slakoth, Pikipek / Trumbeak / Vigoroth / Toucannon | Pansear, Panpour / Simisage / Simisear / Simipour |
| Forest | Nincada, Combee / Ninjask / Vespiquen / Shiftry | Morelull, Foongus / Breloom / Shiinotic / Amoonguss | Pichu, Petilil / Cottonee / Whimsicott / Lilligant |
| Savanna | Phanpy, Shinx / Luxio / Dodrio / Luxray | Electrike, Mudbray / Watchog / Manectric / Mudsdale | Spearow, Vullaby / Braviary / Mandibuzz / Donphan |
| Desert | Hippopotas, Maractus / Krokorok / Krookodile / Hippowdon | Helioptile, Darumaka / Torkoal / Heliolisk / Flygon | Rellor, Orthworm / Sizzlipede / Sandaconda / Rabsca |
| Taiga | Nickit, Yamper / Thievul / Boltund / Ursaluna | Zorua, Fennekin / Braixen / Delphox / Houndoom | Raticate, Furret / Mightyena / Perrserker / Wyrdeer |
| Tundra | Munchlax, Pachirisu / Cryogonal / Beartic / Frosmoth | Cetoddle, Piplup / Prinplup / Empoleon / Cetitan | Rockruff, Swablu / Weavile / Vanilluxe / Avalugg |
| Wetland | Froakie, Totodile / Frogadier / Croconaw / Greninja | Sobble, Squirtle / Wartortle / Drizzile / Blastoise | Shelmet, Karrablast / Lombre / Toxicroak / Ludicolo |
| Coast | Wattrel, Chewtle / Kilowattrel / Drednaw / Slowking | Wimpod, Mareanie / Klawf / Crustle / Golisopod | Ducklett, Quaxly / Quaxwell / Swanna / Quaquaval |
| Upland | Timburr, Riolu / Gurdurr / Lucario / Conkeldurr | Rolycoly, Nacli / Carkol / Naclstack / Coalossal | Drilbur, Axew / Excadrill / Fraxure / Haxorus |

144 sheets use six frames; six use eight asymmetric frames (Morelull,
Amoonguss, Vanilluxe, Croconaw, Greninja, Timburr). Ten use shiny-embedded
art accepted by the existing palette audit. Amoonguss and Nacli have an
identical directional walk pair, so actual animation still needs checking.
Excluded Rufflet, Sandile, Zoroark, Vanillish and Barbaracle
for embedded palette mismatch; Darmanitan, Sawsbuck, Eiscue, Shellos and
Gastrodon require additional default-form/alias-chain auditing.

Gate every 50-species milestone on immutable original 88/150 fingerprints,
multi-seed synthetic and strict terrain survey, linked ROM roster
verification, per-species native presentation including menu restore,
production population/behavior regressions, and linked memory.
Retry unobserved species individually rather than count them as qualified.
No new aquatic species in this proposed path (276 land + 24 aquatic at
300); independent aquatic habitat expansion should be reviewed separately.
The table does not establish movement capability, diet, or combat role.

Modeled (not compiled) synthetic fingerprints for the proposed ordered
catalogs, land/full: 200 `0a600713/d52ec06d`, 250
`8272ec66/ce38b7a0`, 300 `68c2faad/35909efb`. At 300,
seed 42 sees 274/276 land entries; union with seed 123 sees all 276.
These are forecasts for validation, not actual native observations.
