# Contract: drums follow the parts (MG-2073)

- CLI: `midigenesis generate ... --drums-follow-parts`. Without it the output is as before. With `--kick-bass`: exit 5, `cannot be combined`. With `--drums-follow-bass`: the parts rule applies, which includes it.
- Stored request: `"drumsFollowParts": true`, written only when on.
- Notes: `note: section <label>: <track> kicks follow the bass (<n> kicks added or removed)` and
  `note: section <label>: <track> fill fits the parts (<m> of <k> part onsets met before, all now; <n> hits added or removed)`.
- Kicks are GM 35 and 36, toms GM 41, 43, 45, 47, 48 and 50, snares GM 38 and 40. The parts are all tracks that are not drums or percussion.
- The rule reads the written grid before groove and humanization. Those move the notes afterwards as in any song.
