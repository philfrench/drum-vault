# Drum Vault

A tempo-synced combat percussion instrument for Logic Pro (Audio Unit, Apple Silicon).

- A kit stack of up to 6 layers: your drum plugins (Superior Drummer 3, Kontakt libraries and so on), each
  playing the main groove through its own lanes, or a groove of its own
- Kit types: Orchestral, Drum kit and Percussion, each with its own lanes and groove folders
- 80-odd built-in grooves including triplet feels, plus your libraries' own MIDI grooves
- Intensity ladder (Empty to Intense), humanise, swing, fills, half/double time, up to 16 bars
- Combat flow: Explore, Into combat, Combat loop, Out of combat, with a choice of intro and outro styles
- Drag any groove, intensity level or section into Logic as MIDI; Learn mode for lanes; saved kits
- Updates itself

## Installing

Download `Drum-Vault-mac.zip` from the latest [release](../../releases), unzip it and double-click
**Install Drum Vault.command**. See `installer/Read me first.txt` for details.

## Building

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

Add `-DDV_TESTS=ON` and build `DrumVaultTests` to run the checks. Builds and releases run on GitHub Actions
(`.github/workflows/build.yml`); every successful build on `main` publishes a release (add `[no release]` to the commit message to skip).
