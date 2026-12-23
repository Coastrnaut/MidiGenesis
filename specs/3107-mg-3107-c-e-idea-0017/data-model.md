# Data Model: MG-3107

- **Cue sheet (read)**: album.cues.json from MG-2204: rows[] {position, id, start_seconds, length_seconds, gap_seconds}, total_seconds; album.cues.csv with a header and one line per song.
- **Transition (read)**: transition-NN-MM.{json,mid,wav} and its manifest; the json has from{position,id,notes}, to{position,id,notes}.
- **Validation result**: list of defects (text); empty means accepted. Rules: rows == songs in album order; start(k) == sum length(1..k-1) exactly in ms; length(k) == independent length; total == sum; exactly transitions 01-02 and 02-03, each with json, mid and wav (RIFF/WAVE), notes > 0 on both sides.
