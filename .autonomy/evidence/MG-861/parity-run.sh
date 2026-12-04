#!/bin/bash
# MG-861 parity run: Python reference oracle beside the C++ oracle on the same inputs.
set -u
S=C:/GIT/MidiGenesis/.claude/worktrees/slot-4
B=$S/build/windows-msvc
X=$B/Release
O=$1
W=$O/work
rm -rf "$O"; mkdir -p "$W"
PY="python -I"
OR=$S/tests/oracles
PL=$OR/fileformat/planted
PROD=$B/tests/production_midi
LANES=$S/tests/fixtures/production/lanes_expression.json
n=0; same=0
res=$O/results.tsv
: > "$res"
run() {
  n=$((n+1))
  local name=$1 py=$2 cpp=$3
  bash -c "$py" > "$O/$name.py.txt" 2>&1; local pe=$?
  bash -c "$cpp" > "$O/$name.cpp.txt" 2>&1; local ce=$?
  local verdict=differs
  if [ "$pe" = "$ce" ] && cmp -s "$O/$name.py.txt" "$O/$name.cpp.txt"; then verdict=identical; same=$((same+1));
  elif [ "$pe" = "$ce" ]; then verdict=exit-equal-text-differs; fi
  printf '%s\t%s\t%s\t%s\n' "$name" "$pe" "$ce" "$verdict" >> "$res"
}
run production_midi "$PY $OR/smf_reader_independent.py $PROD/ref/piece --project $PROD/piece.mgproj --lanes $LANES" "$X/mg_oracle_smf $PROD/ref/piece --project $PROD/piece.mgproj --lanes $LANES"
run production_midi_fixture "$PY $OR/smf_reader_independent.py $B/artifacts/production_ref/fixture --project $B/artifacts/production_ref/fixture.mgproj --lanes $LANES" "$X/mg_oracle_smf $B/artifacts/production_ref/fixture --project $B/artifacts/production_ref/fixture.mgproj --lanes $LANES"
run production_midi_noproject "$PY $OR/smf_reader_independent.py $PROD/ref/piece" "$X/mg_oracle_smf $PROD/ref/piece"
run smf_reader_selftest "$PY $S/tests/scripts/test_smf_reader_independent.py" "$X/mg_oracle_smf --self-test"
run tempo_map "$PY $OR/tempo_map_oracle.py $S/tests/fixtures/tempo_map/reference_v1.json --self-test" "$X/mg_oracle_tempo_map $S/tests/fixtures/tempo_map/reference_v1.json --self-test"
run visual_fixture "$PY $OR/visual_adapter.py fixture $S/tests/fixtures/visual_events_v1.json" "$X/mg_oracle_visual fixture $S/tests/fixtures/visual_events_v1.json"
run visual_av "$PY $OR/visual_adapter.py av $B/artifacts/AV_ref" "$X/mg_oracle_visual av $B/artifacts/AV_ref"
run visual_av_delayed "$PY $OR/visual_adapter.py av $B/artifacts/AV_ref_delayed" "$X/mg_oracle_visual av $B/artifacts/AV_ref_delayed"
run visual_feed_alignment "$PY $OR/visual_feed_oracle.py $B/tests/visual_feed_pkg/pkg" "$X/mg_oracle_visual feed $B/tests/visual_feed_pkg/pkg"
run export_bundle "$PY $OR/bundle_oracle.py $B/artifacts/Composition_ref" "$X/mg_oracle_bundle $B/artifacts/Composition_ref"
run cli_bundle "$PY $OR/bundle_oracle.py $B/cli-artifacts/Composition_cli" "$X/mg_oracle_bundle $B/cli-artifacts/Composition_cli"
k=0
for f in $PL/valid.mid $(find $PROD/ref/piece $B/cli-artifacts/Composition_cli $B/artifacts/AV_ref -name "*.mid" | sort); do
  k=$((k+1)); b=$(basename "$f" .mid)
  run "dump_${k}_$b" "$PY $OR/smf_reader_independent.py --dump $f" "$X/mg_oracle_smf --dump $f"
done
for f in $PL/corrupt_*.mid; do
  b=$(basename "$f" .mid)
  run "$b" "$PY $OR/smf_reader_independent.py --dump $f" "$X/mg_oracle_smf --dump $f"
done
run tempo_mutated "$PY $OR/tempo_map_oracle.py $PL/tempo_mutated.json" "$X/mg_oracle_tempo_map $PL/tempo_mutated.json"
for v in visual_v2 visual_v1_string visual_schema_x; do
  run "$v" "$PY $OR/visual_adapter.py fixture $PL/$v.json" "$X/mg_oracle_visual fixture $PL/$v.json"
done
cmake -DORACLE=$X/mg_oracle_smf -DEXPORT=$PROD/ref/piece -DPROJECT=$PROD/piece.mgproj -DLANES=$LANES -DWORK=$W/neg -P $OR/fileformat/ProductionNegative.cmake > $O/production_negative_driver.txt 2>&1
echo "driver exit $?" >> $O/production_negative_driver.txt
for c in note_count keyswitch_count last_tick end_tick flipped_stem_byte stem_is_not_conductor_track; do
  run "tampered_$c" "$PY $OR/smf_reader_independent.py $W/neg/$c --project $PROD/piece.mgproj --lanes $LANES" "$X/mg_oracle_smf $W/neg/$c --project $PROD/piece.mgproj --lanes $LANES"
done
run production_midi_negative "$PY $S/tests/scripts/test_production_oracle_negative.py $PROD/ref/piece $PROD/piece.mgproj $LANES" "cmake -DORACLE=$X/mg_oracle_smf -DEXPORT=$PROD/ref/piece -DPROJECT=$PROD/piece.mgproj -DLANES=$LANES -DWORK=$W/neg2 -P $OR/fileformat/ProductionNegative.cmake 2>&1 | tail -1"
cp -r $B/tests/visual_feed_pkg/pkg $W/feed_frames
python -I -c "import json,sys;p=sys.argv[1]+'/visual_feed.json';d=json.load(open(p));d['frames']+=1;json.dump(d,open(p,'w'))" $W/feed_frames
run tampered_feed_frames "$PY $OR/visual_feed_oracle.py $W/feed_frames" "$X/mg_oracle_visual feed $W/feed_frames"
cp -r $B/tests/visual_feed_pkg/pkg $W/feed_cue
python -I -c "import json,sys;p=sys.argv[1]+'/visual_feed.json';d=json.load(open(p));d['beatCues'][1]['sample']+=1;d['sectionCues'][0]['label']='x';json.dump(d,open(p,'w'))" $W/feed_cue
run tampered_feed_cues "$PY $OR/visual_feed_oracle.py $W/feed_cue" "$X/mg_oracle_visual feed $W/feed_cue"
cp -r $B/artifacts/AV_ref $W/av_extra; echo x > $W/av_extra/extra.txt
run tampered_av_extra_file "$PY $OR/visual_adapter.py av $W/av_extra" "$X/mg_oracle_visual av $W/av_extra"
cp -r $B/artifacts/AV_ref $W/av_align
python -I -c "import json,sys;p=sys.argv[1]+'/av_manifest.json';d=json.load(open(p));d['alignment']['points'][0]['sample']+=1;json.dump(d,open(p,'w'))" $W/av_align
run tampered_av_alignment "$PY $OR/visual_adapter.py av $W/av_align" "$X/mg_oracle_visual av $W/av_align"
cp -r $B/cli-artifacts/Composition_cli $W/bundle_notes
python -I -c "import json,sys;p=sys.argv[1]+'/manifest.json';d=json.load(open(p));d['noteCount']+=1;json.dump(d,open(p,'w'))" $W/bundle_notes
run tampered_bundle_note_count "$PY $OR/bundle_oracle.py $W/bundle_notes" "$X/mg_oracle_bundle $W/bundle_notes"
cp -r $B/cli-artifacts/Composition_cli $W/bundle_hash
printf 'x' >> $W/bundle_hash/full_composition.mid
run tampered_bundle_hash "$PY $OR/bundle_oracle.py $W/bundle_hash" "$X/mg_oracle_bundle $W/bundle_hash"
echo "cases=$n identical=$same" >> "$res"
cat "$res"
