# Changelog

All notable changes to GODCODE. One real, tested improvement ships per day.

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
