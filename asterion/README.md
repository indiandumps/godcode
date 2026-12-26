# Asterion · Universe engine 1.0

A C++17 generator for games and interactive star maps. Each address gives you a reproducible galaxy, star or world. You can generate new systems continuously, or jump straight to a particular planet without building the intervening space.

## Explore on a phone or computer

Open **Asterion-Explorer.html** in a modern browser with JavaScript enabled. The page contains the model, data and renderer. It works offline. If a file preview blocks JavaScript, save the file and open it in a browser.

1. Start with **Explore system**, then **View planet**. The starting world is Wynniai 130 e. Its oceans and complex life are fictional. Tap its surface for a terrain sample. Select **h** to visit a ringed giant with five generated moons.
2. Drag to rotate the view and pinch or use **+** and **−** to zoom. Use the center button to reset. On the galaxy map, tap near a point to choose a sampled system.
3. Choose **Nearby** for a 3D map of the Sun and 76 catalog stars. Lines meet the equatorial plane. **Navigate** lets you select individual stars even if their markers overlap. Choose **View coordinates** to see right ascension, declination and XYZ.
4. Choose **Solar System** to follow the planets. The clock opens speed, epoch and distance-scale controls. Set speed to Paused to freeze the orbit positions. All bodies are enlarged for visibility, including in linear distance mode.
5. Select **Next galaxy** to move one cell along the outward survey. Use **Navigate** for a new seed or a specific address. Bookmark locations and return to them through **Navigate**. Pins depend on local browser storage. The download icon exports the current system as JSON.
6. The lower-left pause button stops the background survey. It operates independently of the orbit clock. The browser surveys while the page is visible and resets the session counter when you change cells or seeds. Use the native executable for persistent checkpoints.

### Places to try

| Seed | Cell | Star | What to explore |
| --- | --- | --- | --- |
| 42 | 0,0,0 | s88 | The starting system with nine planets. Planet e is index 3 |
| 42 | 0,0,0 | s100 | A G-type star with a temperate third planet |
| 42 | -1,-1,-1 | s0 | A generated spiral galaxy beyond the Milky Way |
| Any | 0,0,0 | c0 | Sun and eight orbital models |
| Any | 0,0,0 | c1 | Proxima Centauri |
| Any | 0,0,0 | c20 | Tau Ceti |

## Run the native core

The only source file needed for the command-line engine is **universe.cpp**. Use a C++17 compiler. No downloaded libraries, accounts or API keys are needed.

On Linux, macOS or a Unix shell with a C++ compiler, run these commands from the project directory.

```sh
c++ -O3 -std=c++17 -pthread universe.cpp -o universe
./universe test
./universe
```

The last line starts a continuous survey. Press **Ctrl+C** to stop. The convenience script `sh start.sh test` builds and checks the same engine. `sh start.sh` runs the stream.

On Android with Termux and Clang installed, keep the project in an executable location such as your Termux home directory. You can also copy only the source there.

```sh
clang++ -std=c++17 -O3 -pthread universe.cpp -o universe
./universe test
./universe stream --count 8 --delay 500 --save journey.state
```

On Windows, use a Visual Studio Developer Command Prompt with C++ support.

```bat
cl /std:c++17 /O2 /EHsc universe.cpp
universe.exe test
universe.exe stream --steps 3
```

### Continuous generation and resume

```sh
./universe stream --seed 42 --count 64 --delay 250 --save trip.state
```

Every step computes a batch of systems in the next galaxy. The summary includes counts, the galaxy address and a numerical consistency check. Each completed batch saves the next cell, the seed, the day and the star range. Only the latest checkpoint is kept. To resume after stopping, run the following command.

```sh
./universe stream --resume trip.state --delay 250
```

Use a fresh filename with `--save`. The engine refuses to overwrite an existing file that way. Resume reuses the chosen checkpoint by default. Pass output format, delay, step count and desired rock sample again as needed. Avoid simultaneous writers to one checkpoint. An interruption while writing a full batch can replay that batch on resume. Deduplicate by full address if storing the output.

The default burst covers indices s0 through s31 in each galaxy and prints one JSON line. For complete records, specify `--format systems`. For example, this captures eight full systems across two galaxies.

```sh
./universe stream --steps 2 --count 4 --format systems --rocks 8 > sample.jsonl
```

Unbounded output redirected to disk will eventually fill it. Use bounded runs for archive files. A sleeping phone or suspended process can pause generation. The program runs for as long as the operating system keeps it active.

### Query the universe

```sh
./universe system --seed 42 --cell 0,0,0 --star s88 --days 12.5 --rocks 10
./universe surface --star s88 --planet 3 --lat 19.076 --lon 72.878
./universe survey --cell 498113728112568800003,-12,2 --first 200 --count 1000
./universe solar --days 0
./universe catalog
./universe project < examples/catalog.txt
./universe help
```

Most commands emit JSON. The catalog, conversion and stream commands emit one JSON object per line. Planet and moon indices start at zero. Survey and stream accept a batch size of 1 to 1,000,000. For an unattended multi-galaxy run, keep the selected star range inside the smallest generated galaxies. The default range is safe.

**Additional stellar coordinates.** Use `project` with whitespace-separated rows in this order.

```text
Identifier   RA_degrees   Dec_degrees   distance_light_years
```

Omit the header or prefix it with `#`. Supply J2000 angles and distances. Use an ASCII identifier without spaces, such as Proxima_Centauri. Letters, digits, period, plus, minus and underscore are accepted. Right ascension must be in [0,360), declination in [−90,90] and distance nonnegative. The converter processes one row at a time and writes Sun-centered equatorial and Galactic-axis XYZ vectors. It leaves the built-in viewer catalog unchanged. Your source data determines the accuracy.

## Embed in a game

For a C++ project, compile the engine inside **one** translation unit. The included example in `examples/game_loop.cpp` queries a planet, terrain and moon while time advances.

```cpp
#define ASTERION_NO_MAIN
#include "universe.cpp"

int main() {
    using namespace asterion;
    Universe universe("42");
    Cell cell = Cell::parse("0,0,0");
    auto system = universe.get(cell, "s88");
    V3 world = system.at(3, 12.5);           // star-relative au
    V3 satellite = system.satelliteAt(6, 0, 12.5); // relative to planet 6
    auto site = system.sample(3, 19.076, 72.878);
    std::cout << world.x << " " << satellite.y << " " << biomes[site.biome] << "\n";
}
```

The C interface in `api/asterion.h` supports languages and engines that can load native libraries. Build a shared library for your target processor and operating system. On Linux, run `make libasterion.so`. The package ships portable source. Compile it for the target before calling it from a game.

- Open a system with `ast_open`, check the pointer, read its planet count with `ast_count` and release it with `ast_close`.
- For each frame, call `ast_position` with the day and moon index −1 for a planet or a nonnegative index for a moon. Keep local coordinates separate until rendering.
- Use `ast_surface` for generated terrain. Call `ast_json` once with a null output pointer for buffer size, then again with the allocated buffer.
- Treat systems as immutable. Keep player changes, built structures and inventories in a separate save keyed by the full address. The stream checkpoint only tracks survey progress.

## Scale and model boundaries

| Level | Coordinates | Meaning |
| --- | --- | --- |
| Universe | Signed decimal x,y,z | One modeled galaxy per cubic cell with a side of 3,000,000 ly |
| Galaxy | Local offset in ly | Add offset to the cell center, retaining the cell as a separate integer |
| Star | Galaxy-local XYZ in ly | Local origin at galaxy center. The Sun is placed at (−26000, 0, 0) |
| Planet | Star-relative XYZ in au | Generated system plane or J2000 ecliptic for the Solar System |
| Moon | Planet-relative XYZ in au | Aligned to the local system axes |
| Surface | Latitude and longitude in degrees | Signed height parameter, temperature proxy, moisture and biome |

Use the tuple **version, seed, cell, star ID, planet index, moon index** as an identity. Names can repeat. Address strings can grow with travel and are limited by available resources. A two-word random key selects a reproducible recipe. Different addresses may eventually share recipes. The stream walks expanding cubic shells around the origin and retains no visited-cell list. Starting from an arbitrary cell continues in that ordering.

The model generates detail on demand. The Milky Way has 180 billion addressable synthetic slots plus its separate reference sample. That slot count is a design choice. A galaxy image shows only a sample, with illustrative gas, dust and background stars. A fictional system remains reproducible for the same generator version, seed and address. Use the same day to reproduce orbital positions. Tiny floating-point differences are possible across platforms.

The native time argument is in days from Julian date 2451545.0 TDB. Solar positions are approximate and limited to 1800 through 2050. Earth uses the Earth–Moon barycenter. Catalog stars are fixed at J2000 directions. Their proper motions and binary orbits are omitted. Generated positions, climates and life are fictional. The model uses independent Kepler paths, simplified planet spacing and satellite distance checks. It does not simulate general relativity, mutual gravitational perturbations, stellar evolution, galaxy formation or an entire universe of particles. See **SOURCES.md** for the data and limitations.

## Build and test

`make test` on Linux builds the native CLI, embedding example and shared library, rebuilds the viewer, runs the self-test and compares native and JavaScript results. It needs Make, a C++17 compiler, Python 3.9+ and Node.js 18+. For native checks alone use `./universe test`.

`python3 tools/build_viewer.py` regenerates the offline page. It translates the small, typed numerical subset between the PORT markers and combines it with the JavaScript renderer and interface. If you change that subset, keep the simple declarations and record constructors supported by the translator. Run the parity tests after editing. Changes to the built HTML alone are overwritten by a rebuild.
