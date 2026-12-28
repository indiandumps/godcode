# The nearest stars and their exoplanets — researched catalogue

GODCODE builds the real universe slowly, one researched piece at a time.
Piece 3 steps beyond the Solar System: every known stellar system out to
Ross 128 (11.0 light-years), in real distance order, plus the best-known
confirmed exoplanets around them and one famous further system,
TRAPPIST-1. The numbers live in the engine (`src/Godcode.cpp`,
`nearbyStar()` / `exoplanet()`) so the native build, Universe Studio and
the Android app all share one sourced catalogue. Try it:

```sh
./godcode --nearest-stars
```

## The neighbourhood

Distances are present-day parallax distances (Gaia / RECONS-style
compilations), rounded as shown. Stars move, so the order slowly changes:
Ross 248, for example, will be the nearest star in about 33,000 years.
Masses and temperatures are approximate catalogue values.

| System | Type | Distance | Mass (Suns) | Temp. | Confirmed planets | Note |
| --- | --- | --- | --- | --- | --- | --- |
| Proxima Centauri | M5.5V red dwarf | 4.25 ly | 0.122 | ~3,042 K | 2 | Nearest star to the Sun; flare star |
| Alpha Centauri A | G2V Sun-like | 4.34 ly | 1.10 | ~5,790 K | 0 | Near-twin of the Sun |
| Alpha Centauri B | K1V orange dwarf | 4.34 ly | 0.907 | ~5,260 K | 0 | Orbits A every ~80 years |
| Barnard's Star | M4V red dwarf | 5.96 ly | 0.162 | ~3,134 K | 4 | Fastest-moving star across our sky |
| Luhman 16 A/B | L7.5+T0.5 brown dwarfs | 6.50 ly | ~0.032 | ~1,310 K | 0 | Too light to fuse hydrogen — not true stars |
| WISE 0855-0714 | Y4 brown dwarf | 7.43 ly | ~0.006 | ~250 K | 0 | Coldest known neighbour |
| Wolf 359 | M6V red dwarf | 7.86 ly | 0.11 | ~2,800 K | 0 | Candidates only, none confirmed |
| Lalande 21185 | M2V red dwarf | 8.31 ly | 0.39 | ~3,547 K | 2 | Super-Earth + Neptune-like planet |
| Sirius A | A1V white star | 8.60 ly | 2.06 | ~9,940 K | 0 | Brightest star in Earth's night sky |
| Sirius B | DA white dwarf | 8.60 ly | 1.02 | ~25,200 K | 0 | Earth-sized remnant of a dead star |
| Luyten 726-8 (UV Ceti) | M5.5V+M6V red dwarfs | 8.73 ly | 0.10 | ~2,670 K | 0 | Famous flare-star pair |
| Ross 154 | M3.5V red dwarf | 9.69 ly | 0.17 | ~3,340 K | 0 | Young, active flare star |
| Ross 248 | M5.5V red dwarf | 10.31 ly | 0.14 | ~2,950 K | 0 | Future nearest star (~33,000 years) |
| Epsilon Eridani | K2V orange dwarf | 10.48 ly | 0.82 | ~5,084 K | 1 | Young system, Jupiter analogue, debris discs |
| Lacaille 9352 | M1.5V red dwarf | 10.72 ly | 0.48 | ~3,688 K | 2 | Two super-Earths (GJ 887 b and c) |
| Ross 128 | M4V red dwarf | 11.01 ly | 0.168 | ~3,192 K | 1 | Quiet star, temperate Earth-mass planet |

The honest picture: most of our neighbours are dim red dwarfs far too
faint to see with the naked eye. Only Alpha Centauri A/B and Sirius A are
bright in our sky. Even at a tenth of light speed — far faster than any
spacecraft yet built — Proxima Centauri is a ~42-year cruise.

## Known exoplanets

Masses from radial velocity are **minimum masses** (m sin i): the true
mass is that value or larger, because the orbit's tilt is usually unknown.
Years obey Kepler's third law around their own star, T² ∝ a³ / M_star —
the engine's test suite checks every entry within 3%.

| Planet | Distance from star | Year | Mass (Earths) | Habitable zone? | Note |
| --- | --- | --- | --- | --- | --- |
| Proxima Centauri d | 0.029 AU | 5.12 days | ≥0.26 | No | Sub-Earth around the nearest star |
| Proxima Centauri b | 0.048 AU | 11.19 days | ≥1.06 | **Yes** | Nearest exoplanet; atmosphere unknown |
| Proxima Centauri c | 1.49 AU | 5.28 years | ~7 | No | **Disputed** — may be stellar activity |
| Barnard's Star d | 0.019 AU | 2.34 days | ≥0.26 | No | Innermost of four sub-Earths |
| Barnard's Star b | 0.023 AU | 3.15 days | ≥0.30 | No | First of the four found (2024) |
| Barnard's Star c | 0.027 AU | 4.12 days | ≥0.34 | No | Heaviest of the Barnard four |
| Barnard's Star e | 0.038 AU | 6.74 days | ≥0.19 | No | Among the lightest RV planets known |
| Lalande 21185 b | 0.079 AU | 12.95 days | ≥2.69 | No | Super-Earth, closer than the zone |
| Lalande 21185 c | 2.94 AU | 8.07 years | ≥13.6 | No | Neptune-mass world |
| Epsilon Eridani b | 3.52 AU | 7.29 years | ~289 (true) | No | Jupiter analogue, ~0.91 Jupiter masses |
| Ross 128 b | 0.050 AU | 9.87 days | ≥1.35 | **Yes** | Temperate, quiet star; atmosphere unknown |
| TRAPPIST-1 e | 0.029 AU | 6.10 days | 0.69 | **Yes** | 40.7 ly away; 1 of 7 Earth-sized planets |

## Honest uncertainties

- **Habitable zone does not mean habitable.** It is only the distance
  range where starlight could allow liquid water *with a suitable
  atmosphere*. No atmosphere has been measured for Proxima b or
  Ross 128 b, and Proxima's flares may have stripped any air long ago.
- **Proxima c is disputed.** Its ~5.2-year signal may be stellar activity
  or a data-processing artefact; the catalogue flags it unconfirmed and
  never counts it as a known planet. Alpha Centauri A/B likewise have
  candidate signals but no confirmed planet.
- Planet counts are late-2026 figures and keep growing: Barnard's four
  sub-Earths were only confirmed in 2024–2025 (ESPRESSO + MAROON-X), and
  their data rule out anything above ~0.57 Earth masses in that star's
  habitable zone. All four are too hot for liquid water.
- Brown dwarfs (Luhman 16, WISE 0855-0714) and the white dwarf Sirius B
  are included because they are among our nearest neighbours, but they
  are not main-sequence stars and are flagged as such in the engine.
- TRAPPIST-1 (40.7 ly) is beyond the nearest-stars list; planet e is
  included as the famous comparison case — seven Earth-sized planets,
  three (e, f, g) in the habitable zone, masses measured by transit
  timing rather than radial velocity.

## Sources

- Gaia parallax distances and RECONS nearest-star compilations (distances,
  spectral types); OpenStax *Astronomy*, Appendix I, for the classic table.
- NASA Exoplanet Archive (planet periods, semi-major axes, masses),
  including Suárez Mascareño et al. 2025 for Proxima b/d refined masses.
- Basant et al. 2025, *ApJL* 982, L1 — four sub-Earth planets orbiting
  Barnard's Star from MAROON-X and ESPRESSO.
- Bonfils et al. 2018 — Ross 128 b, a temperate exo-Earth around a quiet
  M dwarf at 3.4 parsecs.
- Gillon et al. 2017, *Nature* 542, 456 — seven temperate terrestrial
  planets around TRAPPIST-1.

Next researched piece: famous named nebulae and objects in the Milky Way
(Orion Nebula, Pillars of Creation, Crab, Ring, Omega Centauri…), then
neighbouring galaxies one or two at a time.
