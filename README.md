# GODCODE × ASTERION

Two universe engines combined into one explorable, particle-built cosmos:

- **GODCODE** — a small, hackable C++17 particle-universe compiler, virtual
  machine and renderer, with Universe Studio on the web and a fully offline
  Android app.
- **Asterion** — a deterministic C++17 universe engine with a real nearby-star
  catalog, a NASA JPL-based Solar System model, a C API and an offline explorer.
- **The Living Universe** — one offline page joining both: researched Milky
  Way, Solar System, nearby stars and Local Group, then Asterion's generated
  Deep Field and a joystick-flown Free Universe.

Write a short program, press run, and watch a universe of thousands of
particles evolve — galaxies, eclipses, blooms, waves, helices and Lorenz
attractors included.

## What's inside

- `src/Godcode.cpp` — the whole engine: lexer, parser, bytecode compiler,
  VM, time stepping and software renderer. No dependencies beyond the
  C++17 standard library.
- `web/index.html` — Universe Studio: editor, canvas renderer and the
  WebAssembly build of the engine in one self-contained page. Open it in a
  browser; nothing is uploaded anywhere.
- `android/` — a native WebView shell that packages Universe Studio as a
  fully offline Android app (no permissions, no internet). Save world/photo
  exports go to `Downloads/GODCODE/`; the header **C++** button shows the
  full engine source in-app.
- `web/living-universe.html` — the combined GODCODE × ASTERION experience.
  Open it on Android or desktop; no server or account is required.
- `living-universe/` — Living Universe template and builder. The builder
  extracts the 77-entry star catalog directly from Asterion's C++ source.
- `asterion/` — the complete Asterion engine, viewer sources, C API, examples,
  tests and source notes.

## The Living Universe

Open [`web/living-universe.html`](web/living-universe.html) and choose
**Begin the journey** or **Fly Free Universe**.

1. **Milky Way** — barred spiral, named arms, Orion Spur, Sagittarius A*,
   named nebulae and Omega Centauri.
2. **Solar System** — eight planets in real order, named major moons,
   asteroid belt, Pluto and the Kuiper Belt.
3. **Nearby Stars** — the Sun plus Asterion's 76 catalog stars placed by
   J2000 direction and distance.
4. **Local Group** — Milky Way, Magellanic Clouds, Andromeda, Triangulum
   and Barnard's Galaxy.
5. **Deep Field** — reproducible Asterion galaxies, clearly labelled fictional.
6. **Free Universe** — drag to look around and fly with a joystick through
   endless deterministic sectors, with real named galaxies as landmarks.

The Android layout keeps the universe clear above a compact information sheet
and a separate chapter rail. Drag to orbit, pinch to zoom, use two fingers to
pan, and tap named objects for facts.

Accuracy boundary: real names, order, distances and catalog values are used in
the researched chapters. Spiral-arm, nebula-marker, Local Group and flight-space
positions are schematic visualisations, not survey maps. Solar System distances
and body sizes are compressed for visibility. Generated Deep Field and Free
Universe sector content is fictional and labelled as such.

## Direction: researched first, built slowly

The flagship direction is a proper universe built one researched piece at a
time: Milky Way first, then the Solar System, nearest stars, named nebulae,
neighbouring galaxies and the Local Group. No random blurry nonsense; sharp
particles, correct names, slow motion and sources noted. The earlier random
endless-sector explorer remains a prototype. Design notes:
[docs/ENDLESS_UNIVERSE.md](docs/ENDLESS_UNIVERSE.md).

**EU-1 (2026-12-26) — deterministic sector generator.** Space is an infinite
integer grid of sectors. Nothing is stored: a hash of
`(worldSeed, sectorX, sectorY)` seeds a small PRNG, so the same coordinates
always regenerate the identical sector — galaxies (spiral / elliptical /
irregular, with arms, spin, radius and a stable per-galaxy seed) and
background field stars — on every device, forever. Try it:

```sh
./godcode --sector 42 7 -3
# Sector (7, -3)  seed 42  hash 9b65d148e4eed51e
# 2 galaxies, 50 field stars
#   galaxy 1: spiral at (0.833, 0.895) radius 0.132 arms 3 spin + ...
```

**Researched piece 1 (2026-12-26) — the Milky Way catalogue.** The engine
now carries our own galaxy as sourced data, not decoration: barred-spiral
structure, ~100,000 ly disc, ~30,000 ly central bar, Sagittarius A* at
4.297 million solar masses, the Sun 8.277 kpc from the centre in the minor
Orion (Local) arm, and the five named arms (Scutum-Centaurus,
Sagittarius-Carina, Orion, Perseus, Norma-Outer) with Gaia DR3 mean radii
and pitch angles. Uncertainties are stated, not hidden. Try it:

```sh
./godcode --milky-way
```

Sources and honest uncertainties: [docs/MILKY_WAY.md](docs/MILKY_WAY.md).

**Researched piece 2 (2026-12-27) — the Solar System catalogue.** The Sun
(99.86% of the system's mass, 5,778 K), the eight planets in real order with
NASA fact-sheet distances, years, diameters, spins, tilts, rings and moon
counts (Saturn leads with 274), named major moons, the asteroid and Kuiper
belts, and the five IAU dwarf planets from Ceres to Eris. Every planet is
checked against Kepler's third law (T² ∝ a³) in the test suite. Try it:

```sh
./godcode --solar-system
```

Sources and honest uncertainties: [docs/SOLAR_SYSTEM.md](docs/SOLAR_SYSTEM.md).

**Researched piece 3 (2026-12-28) — the nearest stars and their
exoplanets.** Every known system out to Ross 128 (11.0 ly) in real
distance order — Proxima Centauri (4.25 ly), Sun-like Alpha Centauri A,
Barnard's Star with its four sub-Earth planets, the Luhman 16 and
WISE 0855-0714 brown dwarfs and the Sirius B white dwarf honestly flagged
as not main-sequence stars, mostly dim red dwarfs — plus 12 known
exoplanets with minimum masses and habitable-zone flags (Proxima b,
Ross 128 b and TRAPPIST-1 e in the zone; Proxima c flagged disputed,
never counted). Every exoplanet year is checked against Kepler's third
law around its own star (T² ∝ a³ / M_star). Try it:

```sh
./godcode --nearest-stars
```

Sources and honest uncertainties: [docs/NEAREST_STARS.md](docs/NEAREST_STARS.md).

**Researched piece 4 (2026-12-29) — famous nebulae and clusters.**
Fourteen named Milky Way objects in real distance order — the Pleiades
(444 ly), Helix, Orion, Horsehead, Ring, Veil, Lagoon, Rosette, Eagle
(with the Pillars of Creation inside), Crab (the 1054 supernova),
Carina (~300 ly across), 47 Tucanae, Omega Centauri (~10 million stars,
likely a stripped dwarf-galaxy core) and the Great Hercules Cluster
(24,200 ly) — covering emission, planetary, supernova-remnant and dark
nebulae plus open and globular clusters, with naked-eye flags and
apparent sizes in full Moons (the Veil spans ~6). Uncertain distances
are stated as ranges, not hidden. Try it:

```sh
./godcode --nebulae
```

Sources and honest uncertainties: [docs/NEBULAE.md](docs/NEBULAE.md).

**Researched piece 5 (2026-12-30) — the Magellanic Clouds.** Our two
famous neighbouring galaxies, added one or two at a time: the Large
Magellanic Cloud (49.59 kpc, ~161,700 ly, in Dorado — Tarantula Nebula,
Supernova 1987A, fourth-largest Local Group galaxy) and the Small
Magellanic Cloud (NGC 292, 62.44 kpc, ~203,700 ly, in Tucana — where
Henrietta Leavitt found the Cepheid period–luminosity law), with D25
catalogue sizes, apparent sizes in full Moons (22 and 10), star counts
and metal-poor chemistry (~50% and ~20% of the Sun's heavy elements).
The engine derives their true ~77,700 ly separation from the two
distances and their 20.8° angle on our sky. Try it:

```sh
./godcode --magellanic-clouds
```

Sources and honest uncertainties:
[docs/MAGELLANIC_CLOUDS.md](docs/MAGELLANIC_CLOUDS.md).

**Researched piece 6 (2026-12-31) — the Andromeda Galaxy (M31).** The
nearest large galaxy and the Local Group's largest member: ~778 kpc
(~2.54 million ly) away in Andromeda, naked-eye at magnitude ~3.4,
D25 size ~152,000 ly with a faint extended disc to ~220,000 ly,
~1 trillion stars, a ~120-million-solar-mass central black hole,
460+ globular clusters and 35+ satellite dwarfs (the four brightest —
M32, M110, NGC 185, NGC 147 — catalogued in brightness order). It
approaches us at ~110 km/s; the engine derives the ~6.9-billion-year
constant-speed closing time and states plainly that a merger is now
roughly 50/50 within 10 billion years, not the old certainty. Try it:

```sh
./godcode --andromeda
```

Sources and honest uncertainties: [docs/ANDROMEDA.md](docs/ANDROMEDA.md).

**Researched piece 7 (2027-01-01) — the Triangulum Galaxy (M33).** The
Local Group's third-largest galaxy and its smallest spiral: ~840 kpc
(~2.74 million ly) away in Triangulum, a hard naked-eye object at
magnitude ~5.7 because its light is spread over 2+ full Moons of sky,
D25 size ~61,100 ly and only ~40 billion stars — a distant third behind
Andromeda and the Milky Way. It is a "pure disc" galaxy: no bar, no
classical bulge and no detected supermassive black hole (any central
black hole is ≤ ~1,500 solar masses, an upper limit, not a detection),
yet gas-rich and busy, with NGC 604 among the Local Group's largest
star-forming regions. The engine derives its ~0.72-million-ly true
separation from Andromeda, whose satellite it may be. Try it:

```sh
./godcode --triangulum
```

Sources and honest uncertainties: [docs/TRIANGULUM.md](docs/TRIANGULUM.md).

**Researched piece 8 (2027-01-02) — the Local Group as a whole.** The
neighbours joined into their gravitationally bound family: 134+ known
galaxies within 1 Mpc of the centre (a lower bound — our own disc
hides part of the sky) but only three spirals, in two lobes around
the Milky Way and Andromeda plus isolated field dwarfs like Barnard's
Galaxy and IC 10, the group's only starburst galaxy. The barycentre
lies ~447 kpc from us toward Andromeda; the binding mass is
~2.47 trillion solar masses (other methods 1.6–2.5 trillion), nearly
all dark matter in the two big halos, with a Milky Way / Andromeda
mass ratio of ~0.74. Two sizes are stored and labelled so they are
never confused: the ~6.3-million-ly bound diameter (twice the
zero-velocity radius) and the 5.11 Mpc Local Sheet potential surface.
Try it:

```sh
./godcode --local-group
```

Sources and honest uncertainties: [docs/LOCAL_GROUP.md](docs/LOCAL_GROUP.md).

EU-1 remains the deterministic foundation for generated sectors. Researched
objects are added slowly on top of it rather than replaced by random content.

## Built-in universes

Galaxy · Eclipse · Bloom · Waves · Helix · Lorenz

The starter world builds 5,500 particles. Programs are editable in the
Studio's code tab and can be opened/saved as `.json`, `.gc` or `.txt` files.

## Build and test

GODCODE engine:

```sh
g++ -std=c++17 -O2 -o godcode src/Godcode.cpp
./godcode --test
# PASS  184 checks across compiler, VM, time, renderer, endless sectors
# and the researched Milky Way, Solar System, nearest-stars, nebulae,
# Magellanic Clouds, Andromeda, Triangulum and Local Group catalogues
```

Asterion engine, C API, game example, viewer rebuild and native/JavaScript
parity:

```sh
cd asterion
make test
```

Rebuild the Living Universe after editing its template:

```sh
python3 living-universe/build_living_universe.py
cp living-universe/index.html web/living-universe.html
```

## Build the Android app

Requires JDK 17 and Android SDK build-tools 35. The build is a plain
`aapt2 → javac → d8 → zipalign → apksigner` pipeline (no Gradle, no network):

```sh
cd android
export JAVA_HOME=/path/to/jdk17
export ANDROID_SDK=/path/to/android-sdk
# Signing: point these at your own keystore. Never commit a keystore.
export KEYSTORE=/path/to/your.keystore
export KEYSTORE_PASS=...
export KEY_ALIAS=...
bash build.sh
```

Output: `android/dist/GODCODE.apk` (package `com.godcode.universe`,
min Android 8.0 / API 26).

## Why this exists

Large engines are hard to learn from. GODCODE keeps a complete
compiler → VM → renderer loop in one readable file so learners can trace
how a line of code becomes a moving particle, then change it and see the
result immediately.

## Contributing

Issues and pull requests are welcome — researched galaxies and objects,
renderer effects, language features, tests and documentation especially.
Please run the GODCODE and Asterion test suites before submitting changes.

## License

MIT — see [LICENSE](LICENSE).
