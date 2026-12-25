# GODCODE

A small, hackable particle-universe engine: a C++17 compiler, virtual machine
and renderer in a single source file, with a browser-based Universe Studio
(the same C++ engine compiled to WebAssembly) and a fully offline Android app.

Write a short program, press run, and watch a universe of thousands of
particles evolve — galaxies, eclipses, blooms, waves, helices and Lorenz
attractors included.

## What's inside

- `src/Godcode.cpp` — the whole engine: lexer, parser, bytecode compiler,
  VM, time stepping and software renderer. No dependencies beyond the
  C++17 standard library.
- `web/index.html` — Universe Studio: editor, canvas renderer and the
  WebAssembly build of the engine in one self-contained page. Open it in a
  browser; nothing is uploaded anywhere.
- `android/` — a native WebView shell that packages Universe Studio as a
  fully offline Android app (no permissions, no internet). Save world/photo
  exports go to `Downloads/GODCODE/`; the header **C++** button shows the
  full engine source in-app.

## Built-in universes

Galaxy · Eclipse · Bloom · Waves · Helix · Lorenz

The starter world builds 5,500 particles. Programs are editable in the
Studio's code tab and can be opened/saved as `.json`, `.gc` or `.txt` files.

## Build and test the engine

```sh
g++ -std=c++17 -O2 -o godcode src/Godcode.cpp
./godcode --test
# PASS  80 checks across compiler, VM, time and renderer
```

## Build the Android app

Requires JDK 17 and Android SDK build-tools 35. The build is a plain
`aapt2 → javac → d8 → zipalign → apksigner` pipeline (no Gradle, no network):

```sh
cd android
export JAVA_HOME=/path/to/jdk17
export ANDROID_SDK=/path/to/android-sdk
# Signing: point these at your own keystore. Never commit a keystore.
export KEYSTORE=/path/to/your.keystore
export KEYSTORE_PASS=...
export KEY_ALIAS=...
bash build.sh
```

Output: `android/dist/GODCODE.apk` (package `com.godcode.universe`,
min Android 8.0 / API 26).

## Why this exists

Large engines are hard to learn from. GODCODE keeps a complete
compiler → VM → renderer loop in one readable file so learners can trace
how a line of code becomes a moving particle, then change it and see the
result immediately.

## Contributing

Issues and pull requests are welcome — new universes, renderer effects,
language features, tests and documentation especially. Please run
`./godcode --test` before submitting changes to the engine.

## License

MIT — see [LICENSE](LICENSE).
