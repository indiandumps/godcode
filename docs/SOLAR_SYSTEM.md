# The Solar System — researched catalogue

GODCODE builds the real universe slowly, one researched piece at a time.
Piece 2 is our own Solar System proper: the Sun, the eight planets in real
order, the five IAU dwarf planets and the two great belts. The numbers live
in the engine (`src/Godcode.cpp`, `planet()` / `dwarfPlanet()` and friends)
so the native build, Universe Studio and the Android app all share one
sourced catalogue. Try it:

```sh
./godcode --solar-system
```

## The Sun

| Quantity | Value used | Note |
| --- | --- | --- |
| Type | G-type main-sequence star | "Yellow dwarf" |
| Diameter | 1,392,000 km | ~109 Earths across |
| Surface temperature | 5,778 K | Effective temperature |
| Share of system mass | 99.86% | Everything else is rounding error |
| Age | ~4.6 billion years | Approximate |

## The eight planets

Diameters, rotation and orbital periods and moon counts follow the NASA
NSSDCA Planetary Fact Sheet (metric); distances are semi-major axes in AU
(1 AU = 149,597,870.7 km exactly, IAU 2012). Orbital periods obey Kepler's
third law, T² ∝ a³ — the engine's test suite checks every planet against
it within 2%.

| Planet | Kind | Distance | Year | Diameter | Day (spin) | Tilt | Moons | Major moons |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Mercury | Terrestrial | 0.387 AU | 88 days | 4,879 km | 1,407.6 h | 0.0° | 0 | — |
| Venus | Terrestrial | 0.723 AU | 224.7 days | 12,104 km | 5,832.5 h retrograde | 177.4° | 0 | — |
| Earth | Terrestrial | 1.000 AU | 365.2 days | 12,756 km | 23.9 h | 23.4° | 1 | Moon |
| Mars | Terrestrial | 1.524 AU | 687 days | 6,792 km | 24.6 h | 25.2° | 2 | Phobos, Deimos |
| Jupiter | Gas giant | 5.203 AU | 11.9 years | 142,984 km | 9.9 h | 3.1° | 95 | Io, Europa, Ganymede, Callisto |
| Saturn | Gas giant | 9.537 AU | 29.4 years | 120,536 km | 10.7 h | 26.7° | 274 | Titan, Enceladus, Rhea, Iapetus |
| Uranus | Ice giant | 19.191 AU | 83.7 years | 51,118 km | 17.2 h retrograde | 97.8° | 28 | Titania, Oberon, Umbriel, Ariel, Miranda |
| Neptune | Ice giant | 30.069 AU | 163.7 years | 49,528 km | 16.1 h | 28.3° | 16 | Triton, Proteus, Nereid |

All four giant planets have rings; Saturn's are simply the bright ones.
Venus and Uranus spin retrograde (backwards); Uranus is tilted 97.8°, so it
rolls around the Sun on its side.

## Belts and dwarf planets

- **Asteroid belt** ~2.2–3.2 AU, between Mars and Jupiter. Dwarf planet
  Ceres is its largest body.
- **Kuiper belt** ~30–50 AU, starting around Neptune's orbit — a ring of icy
  worlds including Pluto.

The five IAU-recognised dwarf planets:

| Dwarf planet | Distance | Year | Diameter | Moons | Note |
| --- | --- | --- | --- | --- | --- |
| Ceres | 2.77 AU | 4.6 years | ~940 km | 0 | Largest body in the asteroid belt |
| Pluto | 39.48 AU | 247.9 years | ~2,377 km | 5 | Kuiper belt; largest moon Charon |
| Haumea | 43.22 AU | 284.1 years | ~1,632 km | 2 | Fast-spinning, elongated |
| Makemake | 45.43 AU | 305.3 years | ~1,430 km | 1 | Bright Kuiper belt world |
| Eris | 67.78 AU | 557.5 years | ~2,326 km | 1 | Scattered disc; moon Dysnomia |

## Honest uncertainties

- Moon counts are the NASA fact sheet's late-2026 figures and keep growing:
  surveys keep confirming small moons of the giant planets (Saturn alone
  jumped to 274 in 2025). Other lists may show higher numbers; the catalogue
  states the count it uses instead of pretending finality.
- Dwarf-planet diameters for the most distant worlds are approximate, and
  Haumea is elongated, so a single diameter is a simplification.
- Only the five IAU-recognised dwarf planets are listed as confirmed. Many
  more candidates (Sedna, Quaoar, Orcus, Gonggong…) likely qualify but are
  not yet officially recognised.
- Belt edges are fuzzy zones, not walls; the AU ranges are the commonly
  quoted approximate spans.
- In the Living Universe chapter, Solar System distances and body sizes are
  compressed for visibility. The catalogue values above are the real ones.

## Sources

- NASA NSSDCA, *Planetary Fact Sheet — Metric* (diameters, rotation/orbital
  periods, moon counts) —
  https://nssdc.gsfc.nasa.gov/planetary/factsheet/index.html
- IAU (2012), astronomical unit defined as exactly 149,597,870,700 m.
- NASA Science, *Solar System Exploration* — planet, dwarf-planet, asteroid
  belt and Kuiper belt overviews.

Next researched piece: the nearest stars with real names and distances
(Proxima Centauri, Alpha Centauri A/B, Barnard's Star, Sirius, Vega…) and
their known exoplanets.
