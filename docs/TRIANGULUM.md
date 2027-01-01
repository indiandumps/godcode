# Triangulum Galaxy (M33) — third-largest Local Group galaxy catalogue

GODCODE builds the real universe slowly, one researched piece at a time.
Piece 7 adds the Triangulum Galaxy (M33 / NGC 598), the Local Group's
third-largest galaxy and its smallest spiral, after Andromeda. The
numbers live in the engine (`src/Godcode.cpp`, `triangulum()` and
`triangulumFeature()`) so the native build, Universe Studio and the
Android app share one sourced catalogue. Try it:

```sh
./godcode --triangulum
```

Triangulum is an unbarred spiral in the constellation Triangulum,
tilted ~54° to our line of sight — more face-on than Andromeda, so its
loose, patchy spiral arms show well in photographs. Its total light is
magnitude ~5.7, technically naked-eye, but spread over more than a full
Moon of sky the surface brightness is so low that only an exceptional
dark site and averted vision reveal it. It is one of the most distant
objects a human eye can see at all.

## The catalogue

| Property | Value | Notes |
| --- | --- | --- |
| Designations | M33 / NGC 598 | Messier 33, New General Catalogue 598 |
| Type | SA(s)cd unbarred spiral | Late-type, loosely wound arms |
| Distance | ~840 kpc (~2.74 million ly) adopted | Estimates span ~730–940 kpc |
| D25 size | ~61,100 ly (18.74 kpc) | Standard isophotal catalogue diameter |
| Appears | ~71′ × 42′ catalogue (~2.5 full Moons long) | Engine computes ~77′ from D25 + adopted distance |
| Stars | ~40 billion | A distant third behind M31 and the Milky Way |
| Total mass | ~5×10¹⁰ solar masses | Order of magnitude, dark halo included |
| Central black hole | ≤ ~1,500 solar masses | Upper limit — none detected |
| Bar / bulge | None / no classical bulge | A "pure disc" galaxy |
| Radial velocity | −179 km/s heliocentric | Approaching us |

## A galaxy without a centre

Most large spirals have a central bulge of old stars and a supermassive
black hole millions to billions of times the Sun's mass (Sagittarius A*
is ~4.3 million; Andromeda's is ~120 million). Triangulum has neither:
no bar, no classical bulge, and dynamics of its compact nucleus limit
any central black hole to roughly 1,500 solar masses or less — stored
in the engine as an upper limit, never as a detection. It shows a
galaxy can assemble a large, star-forming disc without a supermassive
engine at its heart.

## Named features

| Feature | Kind | Notes |
| --- | --- | --- |
| NGC 604 | Giant H II region, ~1,500 ly | One of the Local Group's largest star-forming regions; 200+ hot young stars, dozens of times wider than the Orion Nebula |
| NGC 595 | Giant H II region | Another of M33's brightest star-forming complexes |
| M33 X-7 | Stellar black-hole binary | ~15.7 solar-mass black hole, among the most massive known stellar black holes |
| Pisces VII (Triangulum III) | Ultra-faint dwarf candidate | Possible M33 satellite found in 2021 by an amateur astronomer in public survey data; membership still being confirmed |

## Andromeda's companion?

M33 sits ~15° from M31 on our sky. With both distances known, the
engine's `triangulumAndromedaSeparationLy()` (law of cosines, reusing
`separationLy()`) puts them ~0.72 million ly apart in space, matching
the literature's ~0.75 million ly. Water-maser proper-motion
measurements suggest Triangulum is moving toward Andromeda, and a
clumpy hydrogen stream links the two, so M33 may be Andromeda's
satellite or rebounding from a past encounter. That is a live question,
not a settled fact — and it is why Triangulum's pull also enters the
Milky Way–Andromeda merger simulations.

## Honest uncertainties

- **Distance is the softest number.** Published estimates span roughly
  730–940 kpc (2.38–3.07 million ly); averages of many methods land
  near 840–880 kpc. The engine adopts 840 kpc (~2.74 million ly) and
  says "about" wherever it prints it. Every derived size scales with
  this choice.
- **Diameter depends on the definition.** The D25 catalogue size
  (~61,100 ly) counts light above a standard surface-brightness
  threshold; the neutral-hydrogen disc extends much further and is
  warped. There is no edge.
- **Star count and mass are order-of-magnitude.** ~40 billion stars
  and ~5×10¹⁰ solar masses total are statistical estimates; some
  sources quote total masses of 1–4×10¹⁰ solar masses. Either way M33
  is roughly a tenth of the Milky Way by stars.
- **The black-hole figure is a limit, not a mass.** "≤ ~1,500 solar
  masses" means anything heavier would have shown in the nucleus's
  stellar motions. There may be no central black hole at all.
- **Satellite status is unconfirmed both ways.** Whether M33 orbits
  Andromeda, and whether Pisces VII / Triangulum III (or Andromeda
  XXII, catalogued under M31) orbits M33, are open questions.

## Sources

- McConnachie 2012, *AJ* 144, 4 — Local Group catalogue (D25 size
  18.74 kpc, magnitude 5.72, type SA(s)cd, radial velocity).
- Distance literature summarised in the M33 distance reviews
  (estimates 730–940 kpc; adopted ~840 kpc) and Hubble PHATTER survey
  releases (stellar populations, star-formation activity).
- Kormendy & Ho 2013 and nuclear-dynamics studies — no classical
  bulge; central black-hole upper limit ~1,500 solar masses.
- Brunthaler et al. 2005, *Science* — water-maser proper motion
  suggesting motion toward Andromeda; hydrogen-stream studies for the
  M31–M33 link.
- Donatiello et al. 2021 — Pisces VII / Triangulum III discovery in
  public DESI Legacy Imaging Survey data.
- Orosz et al. 2007 — M33 X-7 eclipsing black-hole binary
  (~15.65 solar masses).

Next researched piece: the Local Group as a whole — its full member
census, subgroups and total mass — then the Virgo Supercluster.
