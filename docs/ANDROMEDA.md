# Andromeda Galaxy (M31) — nearest large galaxy catalogue

GODCODE builds the real universe slowly, one researched piece at a time.
Piece 6 adds the Andromeda Galaxy (M31 / NGC 224), the nearest large
galaxy to the Milky Way and the largest member of the Local Group,
after the Magellanic Clouds. The numbers live in the engine
(`src/Godcode.cpp`, `andromeda()` and `andromedaSatellite()`) so the
native build, Universe Studio and the Android app share one sourced
catalogue. Try it:

```sh
./godcode --andromeda
```

Andromeda is a barred spiral in the constellation Andromeda, tilted
~77° to our line of sight, so we see it as a stretched oval rather
than a face-on pinwheel. At magnitude ~3.4 it is visible to the naked
eye from a dark sky — the most distant object most people can see
without a telescope. The light arriving tonight left about 2.5
million years ago, before *Homo sapiens* existed.

## The catalogue

| Property | Value | Notes |
| --- | --- | --- |
| Designations | M31 / NGC 224 | Messier 31, New General Catalogue 224 |
| Type | SA(s)b barred spiral | Spiral with a central bar |
| Distance | ~778 kpc (~2.54 million ly) | Methods agree within a few percent |
| D25 size | ~152,000 ly | Standard isophotal catalogue diameter |
| Extended disc | ~220,000 ly | Faint outer disc, traced in deep surveys |
| Appears | ~3.4° (~6–7 full Moons) | Computed by the engine from D25 size |
| Stars | ~1 trillion | Order of magnitude (see uncertainties) |
| Central black hole | ~120 million solar masses | Literature range ~100–140 million |
| Globular clusters | 460+ known | Mayall II is the most massive |
| Satellite dwarfs | 35+ known | Four brightest catalogued in the engine |
| Approach speed | ~110 km/s toward the Milky Way | One of few blueshifted galaxies |

## Brightest satellites

Dozens of faint dwarf galaxies orbit Andromeda (Andromeda I, II, …
in discovery order). The engine catalogues the four brightest, in
apparent-brightness order — the ones a small telescope can show:

| Satellite | Type | Magnitude | Discovered |
| --- | --- | --- | --- |
| M32 | Compact dwarf elliptical | 8.1 | 1749 |
| M110 (NGC 205) | Dwarf elliptical / spheroidal | 8.5 | 1773 |
| NGC 185 | Dwarf elliptical / spheroidal | 10.1 | 1787 |
| NGC 147 | Dwarf elliptical / spheroidal | 10.5 | 1829 |

M32 is unusually compact and dense and may be the stripped core of a
once-larger galaxy whose outer stars Andromeda tore away. M110, the
largest satellite, still shows dust and young stars. The satellite
system is famously arranged in a thin plane, which is still not fully
explained.

## The coming encounter — honestly uncertain

Andromeda approaches us at ~110 km/s. The engine's
`andromedaClosingYearsAtCurrentSpeed()` divides distance by that
speed: about 6.9 billion years. That is a teaching number, not a
forecast — gravity accelerates the fall as the galaxies near, and
Andromeda's sideways (transverse) motion decides whether they hit,
glance, or miss.

- In 2012, Hubble measurements of the sideways motion suggested a
  nearly head-on merger in ~4 billion years. That became the famous
  headline.
- In 2025, a study combining Hubble and Gaia data, updated masses,
  and the gravitational pull of the Large Magellanic Cloud and the
  Triangulum Galaxy ran 100,000 simulations: only about half merged
  within 10 billion years, and a direct collision in 4–5 billion
  years happened in only ~2% of runs.

So a merger is a real possibility, not a certainty. If it happens,
individual stars almost never collide — the galaxies pass through
each other while gravity rearranges both into (probably) one large
elliptical galaxy over billions of years.

## Honest uncertainties

- **Distance is good, not exact.** Cepheids, the tip of the red giant
  branch and eclipsing binaries give values within a few percent of
  ~765–785 kpc; the engine stores 778 kpc (~2.54 million ly) and
  says "about" wherever it prints it.
- **Diameter depends on the definition.** The D25 catalogue size
  (~152,000 ly) counts light above a standard surface-brightness
  threshold; deep surveys trace a faint extended disc to ~220,000 ly,
  and the stellar halo reaches further still. Galaxies fade out
  gradually — there is no edge. Both sizes are stored, labelled.
- **Star count is order-of-magnitude.** ~1 trillion stars is a
  statistical estimate dominated by faint red dwarfs; the Milky Way's
  100–400 billion is estimated the same way. Andromeda has more
  stars, but total masses (mostly dark matter) are comparable and
  both are uncertain — published Andromeda totals span roughly
  0.8–1.5 trillion solar masses, so the engine stores no total mass.
- **Central black hole mass is a range.** Estimates cluster around
  100–140 million solar masses; ~120 million is stored as a
  representative value, roughly 25–30× Sagittarius A*.
- **Cluster and satellite counts are lower bounds.** "460+" globular
  clusters and "35+" satellite dwarfs grow as surveys go deeper;
  Mayall II, the most massive cluster, may itself be a stripped
  dwarf-galaxy core, like Omega Centauri in the Milky Way.
- **The merger forecast is genuinely open.** See above: the answer
  depends on transverse velocities and masses that are still being
  measured, plus the LMC's and Triangulum's pull.

## Sources

- NASA/ESA Hubble releases on M31 (distance ~2.5 million ly, apparent
  size ~6 full Moons, 2025 mosaic resolving ~200 million stars) and
  the 2012 Sohn & van der Marel transverse-motion measurement.
- Sawala et al. 2025, *Nature Astronomy* — Hubble+Gaia merger
  probability (~50% within 10 Gyr; ~2% direct collision in 4–5 Gyr).
- McConnachie 2012, *AJ* 144, 4 — Local Group catalogue (D25 sizes,
  satellite census); later satellite surveys for the 35+ count.
- Bender et al. and subsequent dynamical studies — central black hole
  mass ~1.0–1.4×10⁸ solar masses.
- Andromeda globular-cluster surveys (460+ clusters, Mayall II) and
  PHAT (Panchromatic Hubble Andromeda Treasury) star-formation and
  stellar-population results.

Next researched piece: Triangulum (M33), the Local Group's third
large spiral, then the Local Group as a whole.
