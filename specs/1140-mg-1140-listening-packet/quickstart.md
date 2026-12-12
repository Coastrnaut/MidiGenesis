# Quickstart: MG-1140 validation

Prerequisites: a Round 8 slot build (agent-ninja-release), copied out of the build tree for any operator use.

1. Targeted tests: `ctest --preset agent-ninja-release -R "listen|loudness_bs1770|listening_check|^(governance|docs)\." -j 8`
   (through the build token). Expected: all pass, including the pinned draw_codes.py expectations (SC-001) and the
   tone cases within 0.1 LU (SC-002).
2. Planted packet (oscillator): `midigenesis_studio_core studio listen packet --config <test lp-config.json> --packet
   <tmp>/packet --key-dir <tmp>/key --bin-manifest <tmp>/bin.manifest --build-branch round8/x --build-commit <sha>
   --renderer osc --json` -> exit 0; prints selection_sha256 and mapping_sha256.
3. `mg_evidence listening-check --packet <tmp>/packet --key-dir <tmp>/key --json` -> exit 0, 0 leaks.
4. Unblind a planted synthetic sheet with `--locked-sha256` of its bytes -> results.csv and counts.json labelled synthetic.
5. Operator use (research, runbook steps 7-9): only with the copied-out binary listed in the bin-manifest, offline,
   outside the quiet window; compare mapping_sha256 with draw_codes.py.
6. Copy-out recipe for research (T037; runbook steps 7-9). Engineering builds no packet.
   - On the slot, at a pushed round8 commit `<C>` on branch `<B>`: build `agent-ninja-release` through the build token.
   - Copy the binary folder out of the build tree (never run binaries in a slot or gate tree):
     `robocopy build\windows-msvc-ninja\Release <BIN> /E /XF *.pdb /XD Testing` (midigenesis_ws.exe, mg_evidence.exe,
     the Qt runtime deployed beside them). `<BIN>` must not lie under out/r6-evidence, out/r6-holdout or the freeze
     worktree (repro_manifest refuses those).
   - Write the MG-1012 manifest outside `<BIN>`: `cmake -DMODE=write -DDIR=<BIN> -DOUT=<BIN>.manifest -P
     cmake/repro_manifest.cmake`; confirm with `-DMODE=check -DDIR=<BIN> -DMANIFEST=<BIN>.manifest`; record
     `cmake -E sha256sum <BIN>.manifest`, `<B>` and `<C>`.
   - Build: `<BIN>\midigenesis_ws.exe studio listen packet --config lp-config.json --packet <PACKET> --key-dir <KEY>
     --bin-manifest <BIN>.manifest --build-branch <B> --build-commit <C> --json`. The tool refuses (`listen.bin_manifest`)
     unless the manifest lists its own sha256. lp-config.json `renderer` names `fluidsynth_library` (absolute path),
     `fluidsynth_sha256`, `soundfont` and `approval_manifest` (MG-294 approval by sha256); `--renderer osc` only by a
     dated research ruling. `<KEY>` is outside `<PACKET>` (research keeps it uncommitted under
     MidiGenesis-out/listening/LP1/; only hashes are committed; tests never write there).
   - Check before hand-over: `<BIN>\mg_evidence.exe listening-check --packet <PACKET> --key-dir <KEY> --json` -> exit 0.
     provenance.json in `<KEY>` names `<B>`, `<C>`, the manifest sha256 and the label
     "exploratory listening; round8 build, not main".
