# Contract: label material reuse (MG-2024)

## Request
`ComposeRequest::shareLabelMaterial` (default false). Off: `composeSong` output is unchanged for every request.

## Behaviour with the flag on
- Section j shares with section i < j when type(i) == type(j) (non-empty), bars, energy and declared tension are equal
  and, with an arrangement template, both sections list the same roles; i is the first such section.
- Chords: the chord events of section i, moved by (start of j - start of i), replace those of j.
- Notes: in every track, notes starting in [start i, end i) are copied to start + (start j - start i), replacing every
  note starting in [start j, end j). Applied after groove and humanization, before lyric, channels and final-chorus lift.
- Report notes: `section <j>: shares <i>'s material (label <type>)`; for a same-type section that cannot share:
  `section <j>: not shared with <i> (<reason>)`.

## Package
`shareLabelMaterial: true` in the request JSON only when on.

## Test
`generators.label_material_reuse` (prints `label_material_check: OK`).
