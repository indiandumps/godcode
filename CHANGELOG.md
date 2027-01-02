# Changelog

All notable changes to GODCODE. One real, tested improvement ships per day.

## 2027-01-02 — Researched piece 8: the Local Group as a whole

- Engine: sourced Local Group catalogue in `src/Godcode.cpp` joining
  pieces 5-7 into their bound family — 134+ known members within
  1 Mpc of the centre (stored as a lower bound; exact census unknown
  because our own disc hides part of the sky), only 3 spirals,
  barycentre 447 +/- 26 kpc from the Milky Way toward Andromeda,
  binding mass (2.47 +/- 0.15)e12 solar masses adopted with the
  1.6-2.5e12 method range stated, Milky Way / Andromeda mass ratio
  0.74, our Galaxy's ~62.6 km/s motion toward the barycentre.
- Two sizes stored and labelled, never confused: bound diameter
  ~6.3 million ly (twice the ~0.96 Mpc zero-velocity radius, where
  group gravity cancels cosmic expansion) vs the 5.11 Mpc Local
  Sheet potential-surface major axis. Parent structures recorded:
  Local Sheet, Virgo Supercluster (~16.5 Mpc to the Virgo Cluster),
  Laniakea basin — with the note that superclusters are not bound.
- Representative members catalogued in distance order: Milky Way,
  LMC, SMC, NGC 6822 / Barnard's Galaxy (field dwarf, ~500 kpc),
  IC 10 (only Local Group starburst galaxy, ~750 kpc, distance
  uncertain), Andromeda, Triangulum — with subgroup labels.
- Helpers: `localGroupBoundDiameterLy()`,
  `localGroupBarycentreToAndromedaKpcApprox()` (~331 kpc, closer to
  M31), `milkyWayShareOfPairMass()` / `andromedaShareOfPairMass()`
  (~43% / ~57%), `virgoClusterDistanceLy()`.
- CLI: `./godcode --local-group` prints the catalogue (alias
  `--localgroup`).
- Docs: `docs/LOCAL_GROUP.md` with member table, the two-sizes
  explanation, sources and honest uncertainties (census floor,
  method-dependent mass, heaviest-galaxy argument, fuzzy subgroup
  edges, unbound superclusters).
- Tests: 12 new checks (census/spirals, barycentre, mass, bound
  diameter vs Local Sheet axis, mass shares, barycentre velocity,
  parent/Virgo distance, member order, cross-catalogue distance
  consistency with the Clouds/M31/M33 entries, lookup clamping).
  Suite now passes 184 checks. Android asset synced.

## 2027-01-01 — Researched piece 7: the Triangulum Galaxy (M33)

- Engine: sourced Triangulum catalogue in `src/Godcode.cpp` — M33 /
  NGC 598, SA(s)cd unbarred spiral in Triangulum, adopted ~840 kpc
  (~2.74 million ly; published estimates span ~730-940 kpc), magnitude
  ~5.72 but low surface brightness so naked-eye only from an
  exceptional dark sky, D25 diameter ~61,120 ly, ~40 billion stars,
  total mass ~5e10 solar, disc tilted ~54 degrees, heliocentric radial
  velocity -179 km/s.
- A "pure disc" galaxy, stored honestly: no bar, no classical bulge,
  and no detected supermassive black hole — any central black hole is
  <= ~1,500 solar masses, an upper limit, never a detection.
- Named features catalogued: NGC 604 (giant H II region ~1,500 ly,
  200+ hot young stars), NGC 595, M33 X-7 (~15.7 solar-mass stellar
  black hole) and Pisces VII / Triangulum III (ultra-faint dwarf
  satellite candidate, membership unconfirmed).
- Helper: `triangulumAndromedaSeparationLy()` reuses `separationLy()`
  with the ~15-degree M31-M33 sky angle to derive their true
  ~0.72 million ly separation; M33 may be Andromeda's satellite or
  rebounding from it, stated as an open question.
- CLI: `./godcode --triangulum` prints the catalogue (alias `--m33`).
- Docs: `docs/TRIANGULUM.md` with feature table, the missing-centre
  story, sources and honest uncertainties (distance spread, diameter
  definitions, star/mass estimates, black-hole limit, satellite
  status).
- Tests: 12 new checks (adopted distance, designations, size vs Milky
  Way/M31, star count, pure-disc flags and black-hole limit, apparent
  size, tilt, radial velocity, M31 separation, mass, features, lookup
  clamping). Suite now passes 172 checks. Android asset synced.

## 2026-12-31 — Researched piece 6: the Andromeda Galaxy (M31)

- Engine: sourced Andromeda catalogue in `src/Godcode.cpp` — M31 /
  NGC 224, SA(s)b barred spiral in Andromeda, ~778 kpc (~2.54 million
  ly), magnitude ~3.44 naked-eye, D25 diameter ~152,000 ly plus faint
  extended disc ~220,000 ly (both stored, labelled), ~1 trillion
  stars, central black hole ~120 million solar masses (~25-30x
  Sagittarius A*), 460+ known globular clusters, 35+ known satellite
  dwarfs, disc tilted ~77 degrees.
- Brightest satellites catalogued in apparent-brightness order: M32
  (8.1, 1749), M110 / NGC 205 (8.5, 1773), NGC 185 (10.1, 1787),
  NGC 147 (10.5, 1829), with notes (M32 possibly a stripped core).
- Helpers: `yearsToCloseAtSpeed(distance, km/s)` and
  `andromedaClosingYearsAtCurrentSpeed()` — at the ~110 km/s approach
  speed the gap would take ~6.9 billion years to close at constant
  speed; docs state the 2025 Hubble+Gaia revision (roughly 50%
  merger chance within 10 billion years, ~2% direct collision in
  4-5 billion) instead of the old certain-collision headline.
- CLI: `./godcode --andromeda` prints the catalogue (alias `--m31`).
- Docs: `docs/ANDROMEDA.md` with satellite table, encounter history,
  sources and honest uncertainties (distance/size definitions, star
  count, total mass, black-hole range, lower-bound counts).
- Tests: 12 new checks (distance vs the Clouds, designations,
  size vs Milky Way, stars/clusters, black-hole ratio, apparent
  size, tilt/satellites, approach/closing time, helper guards,
  satellite order/discovery, lookup clamping). Suite now passes 160
  checks. Android asset copy of the engine synced.

## 2026-12-30 — Researched piece 5: the Magellanic Clouds

- Engine: sourced neighbouring-galaxies catalogue in `src/Godcode.cpp`
  — the Large Magellanic Cloud (ESO 56-115, SB(s)m Magellanic barred
  spiral, Dorado, 49.59 kpc ≈ 161,700 ly) and Small Magellanic Cloud
  (NGC 292, dwarf irregular, Tucana, 62.44 kpc ≈ 203,700 ly), the
  eclipsing-binary distances of Pietrzyński et al. 2019 (~1%) and
  Graczyk et al. 2020 (<2%), with D25 catalogue diameters (32,200 /
  18,900 ly), stellar masses, star counts (~20 / ~3 billion),
  metallicities (~50% / ~20% solar) and naked-eye flags. Famous
  features recorded: Tarantula Nebula + Supernova 1987A (LMC),
  NGC 346 + Leavitt's Cepheid law (SMC).
- Helper: `separationLy(dA, dB, angle)` (law of cosines) and
  `magellanicSeparationLy()` — the Clouds' true ~77,700 ly separation
  derived from their distances and 20.8° sky angle, matching the
  literature; apparent sizes reuse `angularDiameterArcmin()` (LMC
  ~11.4° / 22 full Moons, SMC ~5.3° / 10).
- CLI: `./godcode --magellanic-clouds` prints the catalogue (aliases
  `--neighbour-galaxies`, `--neighbor-galaxies`).
- Docs: `docs/MAGELLANIC_CLOUDS.md` with the Magellanic Bridge/Stream,
  sources and honest uncertainties (diameter definitions, dark-matter
  total mass, first-infall debate).
- Tests: 12 new checks (distance order/values, designations, size vs
  Milky Way, mass/star ratios, metallicities, apparent sizes,
  separation derivation and helper guards, kpc distances, naked-eye
  flags, lookup clamping). Suite now passes 148 checks. Android asset
  copy of the engine synced.

## 2026-12-29 — Researched piece 4: famous nebulae and clusters

- Engine: sourced nebulae/clusters catalogue in `src/Godcode.cpp` — 14
  named Milky Way objects in real distance order (Pleiades 444 ly,
  Helix, Orion, Horsehead, Ring, Veil, Lagoon, Rosette, Eagle, Crab,
  Carina, 47 Tucanae, Omega Centauri, Great Hercules Cluster 24,200 ly)
  with catalogue designations, kind (5 emission, 2 planetary, 2
  supernova remnants, 1 dark, 1 open cluster, 3 globular clusters),
  constellation, adopted distance, visible diameter and naked-eye flag.
  Omega Centauri is flagged as likely a stripped dwarf-galaxy core; the
  Pillars of Creation are noted as one small part of the Eagle Nebula;
  the Tarantula Nebula is deliberately excluded (Large Magellanic
  Cloud, not the Milky Way).
- Helpers: `angularDiameterArcmin(d, distance)` (exact
  2·atan((d/2)/distance)) and `fullMoonsAcross()` — apparent sizes match
  the real sky (Orion ~61′, Lagoon ~92′, Veil ~6 full Moons, Ring ~2′).
- CLI: `./godcode --nebulae` prints the catalogue.
- Docs: `docs/NEBULAE.md` with kind definitions, sources and honest
  uncertainties (nebula distances disagree by 10–20% between good
  sources; sizes depend on where the fading edge is drawn).
- Tests: 12 new checks (distance order, kind counts, Carina vs Orion
  scale, Omega Centauri largest globular, apparent-size agreement,
  Veil widest in our sky, naked-eye flags, lookup clamping). Suite now
  passes 136 checks. Android asset copy of the engine synced.

## 2026-12-28 — Researched piece 3: nearest stars and known exoplanets

- Engine: sourced nearest-stars catalogue in `src/Godcode.cpp` — all 16
  known systems out to Ross 128 (11.01 ly) in real distance order
  (Proxima Centauri 4.2465 ly, Alpha Centauri A/B, Barnard's Star,
  Luhman 16, WISE 0855-0714, Wolf 359, Lalande 21185, Sirius A/B,
  Luyten 726-8, Ross 154, Ross 248, Epsilon Eridani, Lacaille 9352,
  Ross 128) with spectral types, approximate masses/temperatures and
  confirmed-planet counts. Brown dwarfs and the Sirius B white dwarf are
  flagged not main-sequence; most neighbours are dim red dwarfs.
- 12 known exoplanets with host distance/mass, semi-major axes, years,
  minimum masses and habitable-zone flags: Proxima d/b (b in the zone),
  Barnard's four sub-Earths (2024–2025, none in the zone), Lalande 21185
  b/c, the Jupiter analogue Epsilon Eridani b, Ross 128 b (in the zone)
  and TRAPPIST-1 e as the famous further case. Proxima c is included
  flagged DISPUTED and never counted as a known planet.
- Helpers: `keplerPeriodYearsAround(a, M_star)` (Kepler's third law
  around any star), `lightYearsToParsecs()` and
  `yearsAtLightFraction()` (Proxima is ~42 years away even at 0.1c).
- CLI: `./godcode --nearest-stars` prints both catalogues.
- Docs: `docs/NEAREST_STARS.md` with sources and honest uncertainties
  (habitable zone ≠ habitable, minimum masses, disputed candidates).
- Tests: 12 new checks (distance order, red-dwarf majority, non-main-
  sequence flags, Sun-like Alpha Centauri A, planet counts, parsec/0.1c
  helpers, Kepler T² ∝ a³/M_star within 3% for every exoplanet, three
  habitable-zone worlds, exactly one disputed candidate, Barnard four,
  mass order, lookup clamping). Suite now passes 124 checks. Android
  asset copy of the engine synced.

## 2026-12-27 — Researched piece 2: the Solar System catalogue

- Engine: sourced Solar System data in `src/Godcode.cpp` — the Sun
  (1,392,000 km across, 5,778 K, 99.86% of the system's mass, ~4.6 billion
  years old) and the eight planets in real order with NASA NSSDCA fact-sheet
  semi-major axes, orbital periods, diameters, sidereal spins (Venus and
  Uranus retrograde), axial tilts, rings and moon counts (Mercury/Venus 0,
  Earth 1, Mars 2, Jupiter 95, Saturn 274, Uranus 28, Neptune 16), plus
  named major moons for every planet that has them.
- Asteroid belt (~2.2–3.2 AU), Kuiper belt (~30–50 AU) and the five
  IAU-recognised dwarf planets (Ceres, Pluto, Haumea, Makemake, Eris) with
  distances, years, sizes and moons.
- `keplerPeriodYears(a)` helper: Kepler's third law, T² ∝ a³, checked
  against every planet's real period in the test suite.
- CLI: `./godcode --solar-system` prints the catalogue.
- Docs: `docs/SOLAR_SYSTEM.md` with sources and honest uncertainties
  (growing moon counts, approximate dwarf-planet sizes, unrecognised
  candidates).
- Tests: 12 new checks (planet order, Kepler within 2%, Earth/AU anchor,
  size order, retrograde spins, moon-count order, giant-planet rings,
  dwarf planets and belts placement, Sun values, lookup clamping). Suite
  now passes 112 checks. Android asset copy of the engine synced.

## 2026-12-26 — Researched piece 1: the Milky Way catalogue

- Engine: sourced Milky Way data in `src/Godcode.cpp` — barred-spiral
  structure, ~100,000 ly disc, ~1,000 ly thin disc, ~30,000 ly central bar,
  Sagittarius A* (4.297 million solar masses, GRAVITY 2022), Sun 8.277 kpc
  from the centre in the minor Orion (Local) arm, 100–400 billion stars,
  ~160 known globular clusters.
- Five named spiral arms with Gaia DR3 mean Galactocentric radii and pitch
  angles (Scutum-Centaurus, Sagittarius-Carina, Orion, Perseus,
  Norma-Outer), ordered by mean radius; arm-connection uncertainty stated.
- CLI: `./godcode --milky-way` prints the catalogue.
- Docs: `docs/MILKY_WAY.md` with sources and honest uncertainties.
- Tests: 10 new checks (arm order, trailing pitch, Orion/Sun placement,
  kpc→ly conversion, proportions, Sgr A* mass, ranges). Suite now passes
  100 checks. Android asset copy of the engine synced.

## 2026-12-26 — GODCODE × ASTERION: The Living Universe

- Combined GODCODE with the complete Asterion universe engine in one repo.
- Added `web/living-universe.html`: researched Milky Way, Solar System,
  76 nearby catalog stars, Local Group, generated Deep Field and a
  joystick-flown Free Universe in one offline page.
- Android-first layout: clear universe view, compact collapsible information
  sheet, separate chapter rail, decluttered labels, pinch zoom and
  two-finger pan.
- Added Asterion source, viewer, C API, examples, tests and source notes.
  Asterion's missing `viewer/ui.js` was recovered exactly from the prebuilt
  explorer; rebuilding it is byte-identical.
- Direction corrected to researched-first and slow: one or two proper
  galaxies/objects at a time, real names and planets, sharp particles.

## 2026-12-26 — Endless Universe EU-1: deterministic sector generator

- Engine: `generateSector(worldSeed, sectorX, sectorY)` in `src/Godcode.cpp`.
  Space is an infinite integer grid of sectors; a SplitMix64 hash of
  `(worldSeed, sectorX, sectorY)` seeds a small PRNG, so the same coordinates
  always regenerate the identical sector — nothing is stored, nothing is lost.
- Each sector holds 0–3 galaxies (mean ≈ 0.98; 35% of sectors are empty) and
  24–96 background field stars. Galaxies carry type (spiral ≈ 60%,
  elliptical ≈ 25%, irregular ≈ 15%), spiral arms (2–5), spin direction,
  radius, rotation, brightness, hue and a stable per-galaxy seed that later
  phases (star systems, planets) will derive from.
- CLI: `./godcode --sector [seed x y]` prints one sector.
- Tests: 10 new checks (determinism, neighbour/seed separation, bounds and
  validity over 10,000 sectors including negatives, galaxy/field-star
  density, morphology mix). Suite now passes 90 checks.
- Android asset copy of the engine synced.

## 2026-12-25 — Open source release

- GODCODE published under the MIT license: single-file C++17 compiler, VM
  and renderer, Universe Studio on the web (WebAssembly), and a fully
  offline Android app. Built-in universes: Galaxy, Eclipse, Bloom, Waves,
  Helix, Lorenz. Test suite: 80 checks.
- Endless Universe design added (`docs/ENDLESS_UNIVERSE.md`).
