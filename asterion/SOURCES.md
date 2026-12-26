# Reference data and model choices

## Solar System

- [NASA JPL Solar System Dynamics, Approximate Positions of the Planets](https://ssd.jpl.nasa.gov/planets/approx_pos.html). Asterion implements the Table 1 fit and its linear rates. At the requested epoch, the engine solves Kepler’s equation and rotates from the orbit plane to heliocentric J2000 ecliptic axes. The fitted mean anomaly already includes the epoch. Solar orbits are evaluated with zero additional time offset.
- [JPL planetary physical parameters](https://ssd.jpl.nasa.gov/planets/phys_par.html). Radii use the mean values in kilometers. Planet masses use Earth masses, normalized by 5.97217 × 10²⁴ kg. Earth physical values accompany the position of the Earth–Moon barycenter.
- [JPL astrodynamic parameters](https://ssd.jpl.nasa.gov/astro_par.html). The model uses 149,597,870.7 km per astronomical unit. The generated orbital model uses a simplified solar to Earth mass ratio of 332,946.

The fit is valid from 1800 through 2050. JPL gives different nominal errors for each planet. The Earth–Moon barycenter has a nominal radial error of about 6,000 km and Saturn about 1,500,000 km for this fit. Use [JPL Horizons](https://ssd.jpl.nasa.gov/horizons/) if you need high-precision ephemerides. This program is unsuitable for spacecraft navigation.

## Stars and reference frames

- [List of nearest stars, contributors and cited astronomical catalogs](https://en.wikipedia.org/wiki/List_of_nearest_stars). Asterion uses selected numerical facts from the table of systems within 20 light-years. Right ascensions were converted from hours, minutes and seconds to degrees. Declinations were converted to signed decimal degrees. The selection covers 76 nearby stars plus a Sun-centered origin. Some binary components share a rounded distance. The Sun has zero displacement and placeholder angles of zero. Catalog data is a static sample with rounded values and no proper motion correction.
- [ESA Gaia documentation on astrometric transformations](https://gea.esac.esa.int/archive/documentation/GDR4/Data_processing/chap_cu3ast/sec_cu3ast_intro/ssec_cu3ast_intro_tansforms.html). Asterion uses a rounded conventional rotation from equatorial directions to Galactic axes, then translates the Sun to the modeled position on the negative X axis.
- [ESA, Guide to our galaxy](https://www.esa.int/pt/articles/about-us/directorates/science/gaia/guide-to-our-galaxy). The home galaxy uses an approximate 50,000 light-year radial scale and a 26,000 light-year solar offset. The displayed bar, arms, dust and stellar population are procedural illustrations.

## What the generated values mean

The galaxy distribution, central black hole mass parameter, stellar classes and ages, planet system frequencies, ring and moon distributions, and life probabilities are design choices. Independent orbital ellipses avoid crossing at generation. A moon’s maximum radius is limited to 34 percent of its planet’s estimated Hill radius at periapsis. These checks do not establish long-term dynamical stability.

Temperature is a simplified irradiation proxy using the stellar luminosity and orbital size. Surface temperatures add latitude and elevation terms. Moisture and biome are rendering parameters. A life stage of 0, 1 or 2 means none, microbial or complex within the fiction. These values cannot predict habitability. Solar globe textures are artistic and should not be used for geography. The native engine omits Solar System moons and small bodies from the reference model.
