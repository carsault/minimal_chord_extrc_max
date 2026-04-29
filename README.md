# Minimal Chord Extractor (Max) - Standalone Repo

This folder is self-contained and can be used as its own git repository.

## Contents

- `chord_extrc_src/`: vendored C++ source used to build `chord_extrc.mxo`
- `models/`: example model files used by the patch
- `patchers/chord_extrc_smoke_test.maxpat`: minimal live test patch
- `build.sh`: one-command build helper

## Prerequisites

- macOS
- Max 8
- CMake
- libtorch 1.10 CPU

## Build

From this folder:

```bash
chmod +x build.sh
./build.sh download-arm64 Release arm64
```

Intel / Rosetta:

```bash
./build.sh download-x86_64 Release x86_64
```

If you already have libtorch:

```bash
./build.sh /absolute/path/to/libtorch Release arm64
```

Output external:

`chord_extrc_src/externals/chord_extrc.mxo`

Optional auto-copy into Max external folder:

```bash
MAX_EXTERNAL_DIR=~/Documents/Max\ 8/Library ./build.sh download-arm64 Release arm64
```

## Use in Max

1. Make sure `chord_extrc.mxo` is in a Max search path (or use `MAX_EXTERNAL_DIR` above).
2. Open `patchers/chord_extrc_smoke_test.maxpat`.
3. Turn audio on (`ezdac~`).
4. Check Max console for `print chord` output.

## Notes

- If the model path is wrong on another machine, edit the model message box in the patch.
- If Max runs under Rosetta, build `x86_64` and use x86_64 libtorch.
