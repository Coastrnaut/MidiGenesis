# Contract: MGL patch transactions (MG-159)

```cpp
namespace mg::mgl {
std::string revisionOf(const Project& p);
TxLoadResult loadTransactionJson(std::string_view text);
Json transactionToJson(const Transaction& tx);
TxReceipt applyTransaction(Project& p, const Transaction& tx);
TxReceipt undoTransaction(Project& p, const TxReceipt& applied);
ScoreDiff diffProjects(const Project& before, const Project& after);
}
```

JSON: `{"mgl_patch": 1, "base_revision": "r1-<64 hex>", "ops": [...]}`; ops
`{"op":"replace_motif","theme":id,"motif":[pitch|"r"],"rhythm":[duration]}` or with `"intervals":{"start":pitch,"steps":[int|"r"]}`;
`{"op":"revise_chord","harmony":id,"bar":int,"chords":[symbol|roman]}`;
`{"op":"regenerate_phrase","track":id,"section":id | "from":int,"to":int,"seed":int}`;
`{"op":"adjust_track","track":id,"program"?,"channel"?,"engine"?,"mute"?,"transpose"?,"velocity_offset"?}`.

Codes: `mgl.tx.stale_revision`, `mgl.tx.unknown_theme`, `mgl.tx.unknown_harmony`, `mgl.tx.unknown_track`,
`mgl.tx.unknown_section`, `mgl.tx.bar_range`, `mgl.tx.no_engine`, `mgl.tx.inactive_section`, `mgl.tx.range`,
`mgl.tx.locked_track`, `mgl.tx.locked_section`, `mgl.tx.locked_chord`, `mgl.tx.invalid_plan`, `mgl.tx.compile_failed`,
`mgl.tx.timeline_mismatch`, `mgl.tx.argument`, `mgl.tx.schema.*`. Failures leave the project unchanged.
