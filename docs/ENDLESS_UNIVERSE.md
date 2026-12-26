# GODCODE — Endless Universe design

> A full unending universe with no end: multiple galaxies, stars and
> planets, as accurate as practical, and users can explore anywhere.
> — the flagship direction for GODCODE, set 2026-12-25.
>
> Corrected 2026-12-26: do not hurry and do not generate random blurry
> nonsense. Research first and build slowly — one or two proper galaxies per
> day, real names and planets, starting with the Milky Way. Generated sectors
> are the foundation for the Deep Field/Free Universe, clearly separated from
> researched objects.

## The core trick: generate, don't store

An endless universe cannot be stored — it is generated on demand and
regenerated identically every time.

- Space is divided into **sectors** on an infinite integer grid
  `(sectorX, sectorY)` — negative and positive, no edges.
- A deterministic hash of `(worldSeed, sectorX, sectorY)` seeds a small
  PRNG for that sector. Same seed + same coordinates = the exact same
  galaxies, stars and planets, on every device, forever.
- Only sectors near the camera are generated and drawn. Fly in any
  direction and new sectors appear; fly back and everything is exactly
  where you left it. Nothing is saved, yet nothing is ever lost.
- A share link is just `seed + coordinates` — anyone opening it stands
  in the same place in the same universe.

## Zoom levels (level of detail)

Exploration is one continuous zoom, with detail resolving as you approach:

1. **Universe** — galaxies as glowing points/spirals across sectors.
2. **Galaxy** — spiral arms / elliptical glow / irregular clouds resolve;
   individual bright stars appear. Galaxy types follow real morphology:
   spiral, elliptical, irregular, with rotation direction and speed.
3. **Star system** — zoom into a star: its planets orbit in real time.
   Star class (O/B/A/F/G/K/M), colour and temperature follow the
   Hertzsprung–Russell sequence.
4. **Planet** — click for an info card: type, orbital period, distance,
   temperature zone, moons. Moons, rings and asteroid belts included.

Far objects are drawn cheaply (points/sprites); near objects get full
particle treatment. A sector cache keeps endless travel smooth.

## Accuracy rules

"Keep accurate" means the physics relationships are real, even when the
scale is compressed for the screen:

- **Kepler's third law:** orbital period T² ∝ a³ (a = orbital radius).
  Outer planets genuinely move slower, in the correct ratio.
- **Temperature zones:** planet type is decided by distance from its
  star — lava/desert close in, ocean/temperate in the habitable zone,
  ice and gas giants far out.
- **Star colours** follow black-body temperature (blue-hot to red-cool).
- **Galaxy rotation** is differential: inner stars orbit faster than
  outer stars, which is what winds spiral arms.
- **Determinism:** every object has a stable identity derived from its
  coordinates — names, types and orbits never change between visits.

## Exploration controls

- Drag to pan endlessly; scroll / pinch to zoom from universe to planet.
- WASD / arrow keys to fly; coordinates HUD always shows where you are.
- Click any galaxy, star or planet for its info card.
- Bookmarks + share link (seed + coordinates); "warp" to a random galaxy.
- Minimap showing nearby sectors and visited bookmarks.

## Build order (daily increments)

1. Sector generator in the engine + determinism tests.
2. Endless camera in Universe Studio (pan/zoom/coordinates).
3. Galaxy types with rotation and zoom resolution.
4. Star systems with deterministic names and star classes.
5. Planets with Kepler orbits, types and info cards.
6. Moons, rings, asteroid belts.
7. Nebulae and black holes as destinations.
8. Minimap, bookmarks, share links, warp.
9. LOD + sector cache performance pass with benchmarks.
10. Endless Universe release (showcase, changelog, APK).
