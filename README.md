# Drum Vault

A tempo-synced combat percussion instrument for Logic Pro (Audio Unit, Apple Silicon).

- Load your own drum plugins inside it (Superior Drummer 3, Kontakt libraries and so on) in two kit slots
- 24 grooves, a five-step intensity ladder (Empty → Intense), humanise, swing and fills
- Combat flow: Explore, Into combat, Combat loop, Out of combat
- Drag any groove, intensity level or combat section straight into Logic as MIDI
- Learn mode maps each lane to any drum in your kit; save kit setups and recall them in one click
- Audition grooves on/off: with it off, MIDI regions on the track play through the loaded kit
- Updates itself: an "Update to 0.N" button appears when a new release is out (restart Logic afterwards)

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
