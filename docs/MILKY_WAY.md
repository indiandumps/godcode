# The Milky Way — researched catalogue

GODCODE builds the real universe slowly, one researched piece at a time.
Piece 1 is our own galaxy. The numbers below live in the engine
(`src/Godcode.cpp`, `milkyWayArm()` and friends) so the native build,
Universe Studio and the Android app all share one sourced catalogue.
Try it:

```sh
./godcode --milky-way
```

## What the catalogue holds

| Quantity | Value used | Note |
| --- | --- | --- |
| Type | Barred spiral | Central bar + spiral arms, seen from inside |
| Disc diameter | ~100,000 ly | Approximate; the disc has no sharp edge |
| Thin-disc thickness | ~1,000 ly | Where the Sun orbits |
| Central bar | ~30,000 ly end to end | Approximate; length/angle still debated |
| Sagittarius A* | 4.297 million solar masses | Central black hole, GRAVITY 2022 |
| Sun to Galactic Centre | 8.277 kpc (~27,000 ly) | GRAVITY 2022, from stellar orbits |
| Stars | 100–400 billion | Range, not a single invented figure |
| Globular clusters | ~160 known | In the stellar halo; count still grows |

Spiral arms, ordered by mean Galactocentric radius from Gaia DR3 kinematic
tracers (Bobylev & Bajkova 2023):

| Arm | Mean radius | Pitch angle | Kind |
| --- | --- | --- | --- |
| Scutum-Centaurus | 5.493 kpc (~17,900 ly) | −12.04° | Major |
| Sagittarius-Carina | 6.878 kpc (~22,400 ly) | −12.07° | Major |
| Orion (Local) | 8.719 kpc (~28,400 ly) | −12.43° | Minor — the Sun is here |
| Perseus | 10.470 kpc (~34,100 ly) | −12.07° | Major |
| Norma-Outer | 12.289 kpc (~40,100 ly) | −12.43° | Major |

## Honest uncertainties

- Nobody has photographed the Milky Way from outside. Every face-on map,
  including the Living Universe chapter, is a reconstruction from inside.
- How the arm segments connect (two-arm vs four-arm pictures, where Norma
  joins the Outer arm, how long the Orion arm really is) is still debated.
  The table follows one published schematic four-arm pattern plus the local
  Orion arm, ordered by mean radius — that is why Norma-Outer, whose inner
  Norma segment starts near the bar, appears outermost by mean radius.
- Disc diameter, bar length, star count and total mass are ranges in the
  literature. The catalogue stores the range or marks the value approximate
  instead of pretending to precision science does not have.

## Sources

- Bobylev & Bajkova (2023), *Determining the parameters of the spiral arms
  of the Galaxy from kinematic tracers based on Gaia DR3 data* —
  https://arxiv.org/pdf/2308.14021
- GRAVITY Collaboration (2022), stellar orbits around Sagittarius A*:
  Sun–Galactic Centre distance 8,277 pc, black-hole mass 4.297 million Suns.
- ESA Gaia, *Guide to our galaxy* —
  https://www.esa.int/pt/articles/about-us/directorates/science/gaia/guide-to-our-galaxy
- Royal Museums Greenwich, *A guide to the Milky Way: our home galaxy*
  (bar ~30,000 ly, ~160 globular clusters, halo scale) —
  https://www.rmg.co.uk/stories/space-astronomy/guide-milky-way-our-home-galaxy

Next researched piece: the Solar System proper — eight planets with real
order, distances, periods and named major moons.
