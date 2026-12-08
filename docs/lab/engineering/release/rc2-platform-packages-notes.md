# v0.1.0-rc.2 platform packages: input notes

These are input notes for the two packaging features planned after the Round 6 runs of record (after 2026-12-12 23:59 EST): Linux x64 and macOS arm64. They are not a spec. The features get new MG ids and run the full Spec Kit workflow. Nothing here changes a build input before the MG-769 candidate SHA, and v0.1.0-rc.1 is the Windows package only (MG-135).

Owner decisions on 2026-12-08, made in the PM session ("all recommended"):

- Both packages ship as v0.1.0-rc.2, around 2026-12-13 to 14.
- The Linux TGZ is a linux-ci workflow artifact only.
- macOS uses ad-hoc signing, with no Developer ID.
- No GitHub Release page and no binary upload (OD-4 still holds them).

## Shared

- Windows build inputs stay byte-identical. Everything new sits under `if(APPLE)` / `elseif(UNIX)` in `cmake/MidiGenesisInstall.cmake`. The Windows zip is proved unchanged by its package hash.
- Package names:
  - Linux: `MidiGenesis-<version>-linux-x64`
  - macOS: `MidiGenesis-<version>-macos-arm64`
- Every package carries:
  - LICENSE;
  - THIRD_PARTY_NOTICES;
  - the LGPL written offer (OD-1);
  - the Qt licence texts, taken from the per-platform Qt root. The current copy is `if(WIN32)` only.
- If the Linux or macOS build ships FFmpeg, the FFmpeg notice and the same written offer go with it. OD-2 (the VC++ runtime) applies to Windows only.

## macOS (notes from the Mac session, 2026-12-08)

1. On macOS, `qt_generate_deploy_app_script` deploys only `MACOSX_BUNDLE` targets. With `NO_UNSUPPORTED_PLATFORM_ERROR`, the other tools are skipped silently and would ship without Qt: `midigenesis_ws`, `midigenesis_ws_mcp` and `midigenesis_visualhost`. Plan:
   - put those tools inside `MidiGenesis.app/Contents/MacOS`;
   - run `macdeployqt` once, with one `-executable=` per tool.
2. Build the package on macos-ci from the official Qt kit: Qt 6.8.3 on the macos-26 runner. Do not use a local Homebrew Qt, whose dylibs can target a newer macOS than the runner.
3. Ad-hoc signing comes after deploy, because `macdeployqt` breaks the linker signatures. Either:
   - use `-codesign=-`, or
   - run a final `codesign --force --deep -s -`.

   CI then checks the result with `codesign --verify --deep --strict`.
4. Set `INSTALL_RPATH @executable_path/../Frameworks` with `MACOSX_RPATH ON`. CI runs `otool -L` on every binary and fails on any `/opt/homebrew` or runner path.
5. Release notes, first-open text: on macOS 15 and later, Control-click → Open no longer bypasses Gatekeeper. Give two ways in:
   - System Settings → Privacy & Security → "Open Anyway";
   - `xattr -dr com.apple.quarantine MidiGenesis.app`.
6. THIRD_PARTY_NOTICES also covers the plugins that `macdeployqt` adds: platforms/cocoa, imageformats and multimedia.
7. No Python goes in the bundle.
8. Smoke test, all run from inside the `.app`:
   - run `--version --json`;
   - `codesign --verify`;
   - the `otool` path scan.

## Linux

- Use CPACK_GENERATOR `TGZ` with `INSTALL_RPATH $ORIGIN/../lib`, and deploy Qt through the same deploy script (C45 made it run off Windows).
- The smoke test runs on WSL Ubuntu-24.04 from a clone outside `/mnt/c`, and on linux-ci. It extracts the TGZ, then runs `--version --json` with no Qt on `PATH` or `LD_LIBRARY_PATH`.
