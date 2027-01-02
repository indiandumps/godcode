# Local Group — our galaxy group as a whole

GODCODE builds the real universe slowly, one researched piece at a time.
Pieces 5–7 added the neighbours one by one (Magellanic Clouds,
Andromeda, Triangulum); piece 8 joins them into the gravitationally
bound family they belong to. The numbers live in the engine
(`src/Godcode.cpp`, `localGroup()` and `localGroupMember()`) so the
native build, Universe Studio and the Android app share one sourced
catalogue. Try it:

```sh
./godcode --local-group
```

The Local Group is two lobes — the Milky Way with its satellite
dwarfs, and Andromeda with its own — separated by ~800 kpc and falling
toward each other, plus a scattering of isolated field dwarfs. Only
three members are spiral galaxies. Everything else is a dwarf, and
nearly all the mass is dark matter in the two big galaxies' halos.

## The catalogue

| Property | Value | Notes |
| --- | --- | --- |
| Known members | 134+ within 1 Mpc of the centre | Lower bound — exact census unknown |
| Spiral galaxies | 3 | Andromeda, Milky Way, Triangulum |
| Barycentre | 447 ± 26 kpc (~1.46 million ly) from the Milky Way | Toward Andromeda, ~331 kpc from M31 |
| Binding mass | (2.47 ± 0.15) × 10¹² solar masses adopted | Other methods: roughly 1.6–2.5 × 10¹² |
| Mass ratio M_MW / M_M31 | 0.74 ± 0.10 | Milky Way ≈ 43% of the pair's mass |
| Milky Way speed to barycentre | ~62.6 km/s | From the same Hubble-flow study |
| Zero-velocity radius | ~0.96 Mpc | Bound diameter ≈ 6.3 million ly |
| Local Sheet major axis | 5.11 Mpc | Potential surface — **not** the bound group |
| Parent structure | Local Sheet | Then Virgo Supercluster, within Laniakea |
| Virgo Cluster distance | ~16.5 Mpc (~54 million ly) | Far outside; never to be reached |

## Representative members

In distance order from the Milky Way. The full census is 134+ and
growing; these seven show the group's structure — two anchors, their
satellites, and dwarfs that belong to neither lobe.

| Member | Type | Subgroup | Distance |
| --- | --- | --- | --- |
| Milky Way | Barred spiral | Home | — |
| Large Magellanic Cloud | Magellanic barred spiral | Milky Way | 49.59 kpc |
| Small Magellanic Cloud | Dwarf irregular | Milky Way | 62.44 kpc |
| NGC 6822 (Barnard's Galaxy) | Barred dwarf irregular | Field dwarf | ~500 kpc |
| IC 10 | Dwarf irregular / blue compact dwarf | Andromeda (outlier) | ~750 kpc, uncertain |
| Andromeda Galaxy (M31) | Barred spiral | Andromeda anchor | 778 kpc |
| Triangulum Galaxy (M33) | Unbarred spiral | Possibly Andromeda | ~840 kpc |

IC 10 is the Local Group's only known starburst galaxy, packed with
Wolf–Rayet stars; its distance estimates span roughly 660–820 kpc
because it sits behind heavy Milky Way foreground dust. Barnard's
Galaxy is a field dwarf bound to neither big galaxy — its Cepheid
variables were among Hubble's early evidence that "nebulae" are
galaxies far beyond the Milky Way.

## Two sizes, honestly labelled

"How big is the Local Group?" has two defensible answers, and mixing
them up inflates the group almost threefold:

- **Bound diameter ≈ 6.3 million ly** — twice the ~0.96 Mpc
  zero-velocity radius, the surface where the group's gravity exactly
  cancels cosmic expansion. Inside it, galaxies fall toward the
  barycentre or orbit it; outside, expansion wins forever. This is
  the size that means "held together".
- **5.11 Mpc (≈17 million ly) major axis** — a density-matching /
  potential-surface figure for the Local Sheet the group is embedded
  in. It describes the flattened sheet structure, not the bound
  group, and the engine stores it under that name so the two are
  never confused.

## Honest uncertainties

- **The census is a floor, not a total.** 134 members are known
  within 1 Mpc of the centre, but the Milky Way's disc obscures part
  of the sky and ultra-faint dwarfs keep being found in survey data.
  Older books saying "more than 50 galaxies" are simply out of date.
- **Mass depends on method.** The adopted (2.47 ± 0.15) × 10¹² solar
  masses comes from a 2025 study of the "frozen" Hubble flow in the
  group's outskirts, which also gives the 0.74 ± 0.10 mass ratio.
  Zero-velocity-surface fits have given ~(1.6–1.9) × 10¹², timing
  arguments ~2.5 × 10¹². The engine adopts one value and states the
  range wherever it prints it.
- **Which galaxy is heavier is still argued.** The barycentre lying
  closer to Andromeda, and the 0.74 mass ratio, point to M31; some
  Milky Way halo measurements rival it. "Second-largest, possibly
  most massive" is the honest label for home.
- **Subgroup membership is fuzzy at the edges.** Triangulum may orbit
  Andromeda or be rebounding from it; IC 10 is an Andromeda-subgroup
  outlier; field dwarfs like Barnard's Galaxy belong to neither lobe.
  Boundaries drawn at 1 Mpc are conventions, not walls.
- **Superclusters are not bound.** The Local Sheet, Virgo
  Supercluster and Laniakea basin describe where galaxies flow, not
  structures gravity will hold together. Cosmic expansion will pull
  them apart; the Local Group, being bound, survives as one island.

## Sources

- Karachentsev et al. 2025, "The frozen outskirts" (arXiv:2505.06642)
  — binding mass (2.47 ± 0.15) × 10¹² M☉, mass ratio 0.74 ± 0.10,
  Milky Way velocity to barycentre 62.6 km/s.
- Karachentsev et al. 2009; Kashibadze & Karachentsev 2018, *A&A* 609,
  A11 — zero-velocity radius ~0.91–0.96 Mpc and the lower mass
  estimates from that method.
- McConnachie 2012, *AJ* 144, 4 — Local Group catalogue; member census
  since extended to 134+ within 1 Mpc (compilations summarised in the
  Local Group reference article, accessed 2027-01-02).
- Tully et al. 2014, *Nature* 513, 71 — Laniakea basin of attraction;
  Local Sheet / Virgo Supercluster parent structures.
- Mei et al. 2007 (Hubble ACS Virgo Cluster Survey) — Virgo Cluster
  distance ~16.5 Mpc.
- IC 10 distance literature (Cepheid/TRGB/Euclid estimates spanning
  ~660–820 kpc) and NGC 6822 distance ~500 ± 10 kpc, as summarised in
  their reference articles.

Next researched piece: the Virgo Supercluster — the structure the
Local Group sits on the outskirts of — then Laniakea as a whole.
