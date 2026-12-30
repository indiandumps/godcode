# Magellanic Clouds — neighbouring galaxies catalogue

GODCODE builds the real universe slowly, one researched piece at a time.
Piece 5 leaves the Milky Way and adds our two famous neighbouring
galaxies — the Large Magellanic Cloud (LMC) and the Small Magellanic
Cloud (SMC) — one or two galaxies at a time, as directed. The numbers
live in the engine (`src/Godcode.cpp`, `neighbourGalaxy()`) so the
native build, Universe Studio and the Android app share one sourced
catalogue. Try it:

```sh
./godcode --magellanic-clouds
```

Both Clouds are gas-rich dwarf galaxies in the far southern sky, known
to southern-hemisphere peoples long before Ferdinand Magellan's
expedition recorded them in 1519–1522 (hence the name). From a dark
southern site both are naked-eye: hazy detached pieces of the Milky
Way, spanning many full Moons.

## The catalogue

Distances are eclipsing-binary measurements (see sources). Diameter is
the D25 isophotal diameter — where blue surface brightness falls to
25 mag/arcsec² — the standard catalogue size; the bright body is
smaller (see uncertainties). "Appears" is computed by the engine from
size and distance; the full Moon is ~31 arcminutes across.

| Galaxy | Type | Constellation | Distance | D25 size | Appears | Stars | Heavy elements |
| --- | --- | --- | --- | --- | --- | --- | --- |
| Large Magellanic Cloud (ESO 56-115) | SB(s)m Magellanic barred spiral | Dorado | 49.59 kpc (~161,700 ly) | ~32,200 ly | ~11.4° (22 Moons) | ~20 billion | ~50% of the Sun's |
| Small Magellanic Cloud (NGC 292) | Dwarf irregular | Tucana | 62.44 kpc (~203,700 ly) | ~18,900 ly | ~5.3° (10 Moons) | ~3 billion | ~20% of the Sun's |

The Clouds sit ~20.8° apart on our sky. The engine derives their true
separation from the two distances and that angle (law of cosines,
`separationLy()`): about 77,700 light-years (23.8 kpc) apart in space —
more than the ~42,000 ly difference in their distances from us, because
the SMC is also off to the side.

## The Large Magellanic Cloud

The prototype Magellanic spiral: a lopsided, off-centre stellar bar
with one looping arm, about a third of the Milky Way's diameter and
the fourth-largest galaxy in the Local Group (after Andromeda, the
Milky Way and Triangulum). It is still forming stars vigorously.

- **Tarantula Nebula (30 Doradus)** — the largest and most active
  star-forming region in the Local Group, hundreds of light-years
  across; nothing in the Milky Way matches it. Its dense core cluster
  R136 holds some of the most massive stars known (R136a1, roughly
  150–200 solar masses by recent estimates).
- **Supernova 1987A** — a blue supergiant on the Tarantula's outskirts
  exploded in February 1987, the nearest supernova seen since Kepler's
  in 1604 and the first detected in neutrinos. JWST has since found
  evidence of the cooling neutron star it left behind.
- Hundreds of open clusters, dozens of globular clusters and hundreds
  of planetary nebulae are catalogued in it.

## The Small Magellanic Cloud

A dwarf irregular, elongated and stretched by the LMC's tides — seen
nearly end-on, its depth along our line of sight rivals its width. It
may once have been a barred spiral that the interaction disrupted.

- **Henrietta Leavitt's Cepheids** — studying variable stars in the
  SMC, Leavitt found in 1912 that a Cepheid's period reveals its true
  brightness. That period–luminosity law became the yardstick that
  measured the distances to other galaxies and the expansion of the
  universe.
- **NGC 346** — its brightest young star cluster and star-forming
  region. With only ~20% of the Sun's heavy elements, the SMC forms
  stars under conditions resembling galaxies billions of years ago.
- It holds just one true globular cluster, NGC 121.

## The Magellanic System

The two Clouds are interacting with each other, not just passing by:
a bridge of gas (the Magellanic Bridge) joins them, they share a
common gaseous envelope, and the Magellanic Stream — a filament of
hydrogen gas with essentially no stars — trails ~150° across the sky
behind them, with a Leading Arm ahead. Much of that gas was likely
pulled out of the SMC by the LMC's tides.

## Honest uncertainties

- **Distances are excellent, centres are fuzzy.** Eclipsing binaries
  pin the LMC to ~1% and the SMC to better than 2% — among the best
  distances beyond the Milky Way, which is why the Clouds anchor the
  cosmic distance ladder. But both galaxies are extended and tilted,
  and the SMC is stretched along our line of sight by tens of
  thousands of light-years, so "the distance" means the centre.
- **Diameter depends on the definition.** The D25 catalogue sizes
  (~32,200 and ~18,900 ly) count faint outer stars; the bright bodies
  are ~14,000 ly (LMC, per ESO) and ~7,000 ly (SMC). Galaxies fade out
  gradually — there is no edge to measure. The engine stores D25 and
  says so wherever it prints it.
- **Star counts and stellar masses are order-of-magnitude.** Most
  stars are faint red dwarfs counted statistically, not one by one:
  ~20 billion (LMC) and ~3 billion (SMC) stars, ~3×10⁹ and ~4×10⁸
  solar masses in stars, are representative literature values, not
  exact tallies.
- **Total mass including dark matter is far less certain.** The LMC's
  halo may total ~1.4×10¹¹ solar masses — around a tenth of the Milky
  Way — which would make it a heavyweight that bends the Milky Way's
  disc and drags a wake through its halo. Estimates still move as
  models improve, so the engine does not store a total mass.
- **First infall or old satellite? Still debated.** Hubble proper
  motions show the Clouds moving fast; many models have them on their
  first passage past the Milky Way (or at most one earlier orbit),
  rather than the many orbits once assumed. The answer depends on the
  Milky Way's own mass, which is itself uncertain.
- **Metallicities are averages.** ~50% (LMC) and ~20% (SMC) of solar
  describe young stars and gas; older populations are poorer still.

## Sources

- Pietrzyński et al. 2019, *Nature* 567, 200 — LMC distance 49.59 kpc
  from 20 eclipsing binaries, ~1% precision.
- Graczyk et al. 2020, *ApJ* 904, 13 — SMC distance 62.44 kpc from 15
  eclipsing binaries, better than 2%.
- McConnachie 2012, *AJ* 144, 4 — Local Group dwarf catalogue (D25
  sizes, stellar masses, apparent sizes).
- Besla et al. 2007/2010 and later Magellanic System reviews — first
  infall, the Bridge/Stream/Leading Arm, LMC tides on the SMC.
- NASA/ESA Hubble and JWST releases on the Tarantula Nebula, R136,
  SN 1987A and NGC 346; ESO VISTA Magellanic Clouds survey releases
  for the bright-body sizes and star counts.
- Leavitt & Pickering 1912 — the Cepheid period–luminosity relation
  from SMC variables.

Next researched piece: the next neighbouring galaxies one or two at a
time — Andromeda (M31), then Triangulum (M33).
