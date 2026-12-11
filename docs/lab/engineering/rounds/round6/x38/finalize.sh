#!/usr/bin/env bash
# X38: run-meta, attempts recompute (bench sub-runs), sha256 manifest, off-tree copy. Usage: finalize.sh RUN_DIR SOURCE_NAME
set -u
RUN="$1"; SRC="$2"; BIN=C:/GIT/MidiGenesis/out/x38-bin/6d4cc7969
for d in "$RUN"/seed-*; do [ -f "$d/checkpoint.jsonl" ] && python -I C:/GIT/MidiGenesis/out/x38-tools/attempts.py "$d" "$BIN/midigenesis.exe"; done
{
  echo "{"
  echo " \"build_commit\": \"6d4cc7969f082dd02ec540759aef3dcf92aa0dd2\","
  echo " \"branch\": \"run/x38-regen\", \"preset\": \"agent-ninja-release\","
  echo " \"compiler\": \"MSVC cl 19.51.36260.0 (toolset 14.51.36231, VS 18 Community, Hostx64/x64)\","
  echo " \"qt\": \"6.11.1 msvc2022_64\","
  echo " \"binaries_manifest\": \"C:/GIT/MidiGenesis/out/x38-bin/6d4cc7969/bin-manifest.sha256\","
  echo " \"mg_qt_tests_sha256\": \"$(sha256sum $BIN/mg_qt_tests.exe | cut -c1-64)\","
  echo " \"midigenesis_sha256\": \"$(sha256sum $BIN/midigenesis.exe | cut -c1-64)\","
  echo " \"note\": \"X38 regeneration (deviation item 23): a new sample on this build, not the record. attempts.jsonl recomputed_offline fields use the CLI (engine fallback on, fallbacks announced), not the harness turn (fallback off).\""
  echo "}"
} > "$RUN/run-meta.json"
( cd "$RUN" && find . -type f ! -name MANIFEST.sha256 -print0 | sort -z | xargs -0 sha256sum > MANIFEST.sha256 )
DEST="C:/GIT/MidiGenesis-out/x38/$SRC/$(basename "$RUN")"
mkdir -p "$DEST" && cp -r "$RUN"/. "$DEST"/
( cd "$DEST" && sha256sum -c --quiet MANIFEST.sha256 ) && echo "copy verified $DEST"
echo "manifest sha256 $(sha256sum "$RUN/MANIFEST.sha256" | cut -c1-64) files $(wc -l < "$RUN/MANIFEST.sha256")"
