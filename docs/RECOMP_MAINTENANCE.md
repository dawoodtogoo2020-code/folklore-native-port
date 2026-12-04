# Folklore recomp maintenance

The owner-build project vendors its own engine snapshot. Updating the upstream
ps3recomp fork does not update this kit. Keep a pinned, independently tested
Windows baseline before trying newer engine code.

## November 27, 2026

- Corrected the static timing scanner to match the load width, invalidate the
  register range overwritten by `lmw`, and include the selected address window
  in JSON. Results are still static leads, not timing or gameplay evidence.
- The owner texture workflow now leaves both pack tiers disabled if extraction
  misses required inputs or a tier contains unverified .frp files. It preserves
  the inputs and the unverified packs instead of deleting them.
- The upstream [Folklore change #447](https://github.com/sp00nznet/ps3recomp/pull/447)
  was closed unmerged. Do not merge the old mega-PR or use it as a wholesale
  update. Dependency/build wiring and FPSCR cleanup can be reviewed separately.
  The [renderer provenance draft](https://github.com/dawoodtogoo2020-code/ps3recomp/pull/1)
  does not establish MSAA sample order or shadow behavior; keep attribution and
  isolate unresolved changes.
- [ps3recomp v0.20.0](https://github.com/sp00nznet/ps3recomp/releases/tag/v0.20.0)
  is a comparison target, not a replacement pin. The [RSX foliage candidate
  #815](https://github.com/sp00nznet/ps3recomp/pull/815) remains separate. If
  black foliage is reproduced, compare its synthetic regression and a
  matched Windows raster capture before adopting anything.
- Acceptance still needs a reproducible Windows boot, save/load, combat and
  physical soul capture. Establish renderer correctness before any DLSS or
  path-tracing performance claim; validate Steam Deck and Android separately.

Use the [Windows gameplay acceptance checklist](WINDOWS_GAMEPLAY_ACCEPTANCE.md)
to record the exact build tested and separate physical capture from fallback.
The October release and a build from this maintenance branch need independent
receipts; a pass on one does not validate the other.

The timing scan now clears transient register tracking after conditional
branches and on entry to same-segment direct branch targets. The test fixtures
cover skipped assignments, backwards branches and absolute destinations.
This avoids a class of false load matches; it can omit legitimate references
rather than assume a single route. It is not full control-flow or TOC analysis.

The synthetic setup and launcher checks use real host paths with controlled
lengths instead of depending on the temp-directory prefix or interpreting a
literal Windows path on POSIX. These changes do not alter the runtime limit.

The synthetic native CLI isolation test supplies tool availability while
exercising the actual argument parsing and plan generation. It does not
relax production tool requirements or prove native execution.

Synthetic builder resume checks supply a Windows platform only to the builder
module and replace unrelated generation input hashes. They verify that flagged
output paths are rejected before reading the checkpoint and changed inputs
before verifying or executing generated outputs. A separate test exercises
the real non-Windows entry-point guard. A real NTFS junction still needs Windows.

## Standalone Linux save I/O check

This synthetic fixture does not need game files or a GPU. Run from the
repository root with GCC and a GNU-compatible linker:

```sh
(
  set -eu
  cd engine
  scratch=$(mktemp -d)
  trap 'rm -f -- "$scratch/save-io"; rmdir -- "$scratch"' EXIT
  gcc -std=gnu17 -O2 -D_FILE_OFFSET_BITS=64 -ffunction-sections -fdata-sections \
    -DNDEBUG -UNDEBUG -I include libs/system/tests/test_savedata_io.c \
    -Wl,--gc-sections -o "$scratch/save-io"
  "$scratch/save-io"
)
```

The final `-UNDEBUG` keeps the fixture’s assertions on even if release flags
define `NDEBUG`. Reversing those two flags must fail compilation. This
exercises synthetic save/load and the POSIX seek path, not a native Windows
build or an in-game save. The CMake metadata-format test is separate.

The owner-build installer fingerprints the `engine` and `client` source trees,
including tests. Updating this fixture changes that fingerprint even though
the runtime is unchanged. To resume an existing workspace, use the exact
source kit that created it. To test the updated source, use a new workspace.
Leave existing saves, launcher settings and installer receipts untouched.
