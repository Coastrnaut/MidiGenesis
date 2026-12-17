# Contract: chart-morph in-place re-pitch

Request: unchanged chart-morph shape, `morph.strategy` one of the 29 ops, `morph.seed` 0..2147483647, optional
`indices`, `input_policy`; op parameters are those of the catalogue entry.

Guarantees: same note count and order; start and velocity unchanged; duration unchanged except reported trims (`repitch_trims`: index, duration_before, duration_after); changed pitches in the chart key;
locked and unselected notes unchanged.

Refusals: `edit.repitch` ("<op> produced no notes in the section" or "<op>: <op refusal message>"); existing codes
(`chart.morph.role` on percussion lanes, `edit.scope`, `registry.*`).

Catalogue: `editorFor(id)` fields `pitch`, effect `repitch`; `editorSource(id)` = `repitch`; class `profile`.
CTests: `catalog.mg3645_repitch_fields`, `catalog.mg3645_repitch_replay`, `catalog.mg3645_chart_morph`,
`catalog.mg3645_clavinet_noops`.
