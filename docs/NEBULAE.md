# Famous nebulae and clusters — researched catalogue

GODCODE builds the real universe slowly, one researched piece at a time.
Piece 4 stays inside the Milky Way and names its famous clouds and star
clusters: fourteen objects in real distance order, from the Pleiades
(444 light-years) to the Great Hercules Cluster (24,200 light-years).
The numbers live in the engine (`src/Godcode.cpp`, `nebula()`) so the
native build, Universe Studio and the Android app share one sourced
catalogue. Try it:

```sh
./godcode --nebulae
```

## The five kinds of nebula (and two kinds of cluster)

- **Emission nebula** — a star-forming cloud of hydrogen made to glow by
  hot young stars inside it (Orion, Lagoon, Rosette, Eagle, Carina).
- **Planetary nebula** — the glowing shell thrown off by a dying
  Sun-like star (Helix, Ring). The name is a historical accident: they
  have nothing to do with planets.
- **Supernova remnant** — debris of a massive star that exploded
  (Veil, Crab).
- **Dark nebula** — cold dust seen only as a silhouette against glowing
  gas behind it (Horsehead).
- **Reflection nebula** — dust scattering starlight blue (the haze
  around the Pleiades, which the cluster is currently passing through;
  the dust is not where the stars were born).
- **Open cluster** — a loose family of young stars born together
  (Pleiades, ~100 million years old).
- **Globular cluster** — a dense ball of hundreds of thousands to
  millions of ancient stars, orbiting in the Milky Way's halo
  (47 Tucanae, Omega Centauri, M13).

## The catalogue

Distances and sizes are approximate adopted values (see uncertainties
below). "Appears" is the apparent size in our sky, computed by the
engine from size and distance; the full Moon is ~31 arcminutes across.

| Object | Kind | Constellation | Distance | Size | Appears | Note |
| --- | --- | --- | --- | --- | --- | --- |
| Pleiades (M45) | Open cluster | Taurus | 444 ly | ~17 ly | ~132′ (4.3 Moons) | Seven Sisters; blue reflection haze |
| Helix Nebula (NGC 7293) | Planetary | Aquarius | ~655 ly | ~3 ly | ~16′ | One of the nearest planetary nebulae |
| Orion Nebula (M42) | Emission | Orion | ~1,344 ly | ~24 ly | ~61′ (2 Moons) | Nearest massive star formation; Trapezium inside |
| Horsehead Nebula (B33) | Dark | Orion | ~1,400 ly | ~3.5 ly tall | ~9′ | Dust silhouette against glowing gas |
| Ring Nebula (M57) | Planetary | Lyra | ~2,300 ly | ~1.3 ly | ~2′ | Textbook ring; central white dwarf |
| Veil Nebula (Cygnus Loop) | Supernova remnant | Cygnus | ~2,400 ly | ~130 ly | ~186′ (6 Moons) | Exploded ~10,000–20,000 years ago |
| Lagoon Nebula (M8) | Emission | Sagittarius | ~4,100 ly | 110 × 50 ly | ~92′ (3 Moons) | Toward the galactic centre |
| Rosette Nebula (NGC 2237) | Emission | Monoceros | ~5,200 ly | ~130 ly | ~86′ | Central cluster blew the hollow out |
| Eagle Nebula (M16) | Emission | Serpens | ~5,700 ly | ~56 ly | ~34′ | Pillars of Creation inside, each ~4–5 ly tall |
| Crab Nebula (M1) | Supernova remnant | Taurus | ~6,500 ly | ~11 ly | ~6′ | Supernova seen in 1054; pulsar at centre |
| Carina Nebula (NGC 3372) | Emission | Carina | ~8,500 ly | ~300 ly | ~121′ (3.9 Moons) | Holds Eta Carinae; southern sky |
| 47 Tucanae (NGC 104) | Globular cluster | Tucana | ~14,700 ly | ~120 ly | ~28′ | Second-brightest globular cluster |
| Omega Centauri (NGC 5139) | Globular cluster | Centaurus | ~17,700 ly | ~172 ly | ~33′ | ~10 million stars; likely stripped dwarf-galaxy core |
| Great Hercules Cluster (M13) | Globular cluster | Hercules | ~24,200 ly | ~168 ly | ~24′ | Finest northern globular cluster |

Seven of the fourteen are visible to the naked eye from a dark site
(Pleiades, Orion, Lagoon, Carina, 47 Tucanae, Omega Centauri and M13).
The Veil looks widest in our sky — about six full Moons across — even
though Carina is physically far larger, because the Veil is much closer.

## Honest uncertainties

- **Nebula distances are hard.** Gas has no parallax; distances come
  from the stars embedded in or near it, and good sources disagree by
  10–20%: Orion is quoted 1,267 ly (recent VLBA/Gaia parallaxes) to
  1,500 ly (NASA outreach rounding), Carina 7,500–8,500 ly, the Ring
  2,000–2,600 ly, the Eagle 5,700 ly (Gaia) to 7,000 ly (older Hubble
  era). The catalogue adopts a commonly used middle value for each.
- **Sizes depend on where the edge is drawn.** Nebulae fade gradually.
  The Helix main ring is ~3 ly across but its faint halo is several
  times larger; globular-cluster diameters likewise grow if faint outer
  stars are counted (Omega Centauri's halo spans ~55′). Physical size
  also scales with the adopted distance, so it inherits that error.
- **Globular-cluster distances** follow Baumgardt & Vasiliev (2021),
  built on Gaia-era data; older catalogues put 47 Tucanae, Omega
  Centauri and M13 noticeably closer.
- **Omega Centauri may not be a true globular cluster.** Its size,
  mass (~4 million Suns) and mixed stellar populations suggest it is
  the surviving core of a dwarf galaxy the Milky Way captured and
  stripped. It is catalogued here as a globular cluster because that is
  how it appears, with the caveat stated.
- **The Pillars of Creation are a small part of the Eagle Nebula.**
  Each pillar is ~4–5 ly tall — about the distance from the Sun to
  Proxima Centauri — inside a ~56 ly cloud. The tallest spire in the
  nebula reaches ~9.5 ly.
- **The Tarantula Nebula is deliberately absent.** It is the largest
  star-forming region nearby, but it sits in the Large Magellanic
  Cloud, a neighbouring galaxy — it belongs to a later piece, not this
  Milky Way catalogue.

## Sources

- NASA Hubble Messier catalogue pages (M1, M8, M13, M16, M42, M45, M57)
  and NASA/ESA nebula releases for distances, sizes and descriptions.
- Menten et al. 2007 and later VLBA parallax work on Orion (414 pc,
  then ~389 pc); Gaia parallaxes for the Eagle cluster NGC 6611
  (~5,700 ly) and the Pleiades (444 ly, settling the Hipparcos dispute).
- Baumgardt & Vasiliev 2021, *MNRAS* 505, 5957 — Milky Way globular
  cluster distances (47 Tucanae, Omega Centauri, M13).
- Harris catalogue of Milky Way globular clusters (sizes, star counts);
  standard references for Omega Centauri as a stripped dwarf-galaxy core.
- OpenStax *Astronomy* chapters on nebulae, star clusters and the
  interstellar medium for the kind definitions.

Next researched piece: neighbouring galaxies one or two at a time,
starting with the Large and Small Magellanic Clouds, then Andromeda
(M31) and Triangulum (M33).
