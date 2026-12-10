# Research: MG-1140

1. **Draw algorithm** - Decision: b5 Revision 3 = runbook b64 §6 exactly (forward partial Fisher-Yates; full shuffle
   from the back; call order draw stream A1-A3, B pool, lane cut, stratum, fill; order stream sides, A order, B order,
   codes A then B; whole-code redraw on collision). Rationale: rulings §66 G3; runbook step 9 requires equality.
   Alternatives: b5 Rev 2 wording alone (left four details open, rejected by §66).
2. **Digests** - Decision: `mapping_sha256` and `selection_sha256` with the exact bytes of draw_codes.py
   (`json.dumps(sort_keys=True)` default separators for selection). Rationale: §66 G4. Alternative: canonical JSON of
   the product (would differ from the oracle).
3. **Oracle agreement in tests** - Decision: pinned expectations from one draw_codes.py run at a named research/paper
   commit; CTest runs no Python. Rationale: C++-only tooling rule; oracle stays independent (§66 G3).
4. **BS.1770-5** - Decision: Annex 1 algorithm, coefficients derived at the render rate from libebur128's published
   prototype constants (b5 §5.3, b43). Rationale: ITU publishes 48 kHz only; b43 shows 0.0053 dB agreement 20 Hz-16 kHz.
   Alternatives: hard-coded 48 kHz coefficients at 44.1 kHz (wrong response); resampling to 48 kHz (second render-ish
   path, rejected).
5. **Render path** - Decision: existing SynthBackend implementations only (MG-294 FluidSynth, MG-284 oscillator),
   injected into the Qt-free studio family by the host. Rationale: §66 G1 single-render rule. Note: §67 says
   "MG-1102's single render path"; MG-1102 is the lock/edit-cost oracle, so the reference is read as MG-294.
6. **Provenance** - Decision: `provenance.json` in the key folder; bin-manifest in MG-1012 format must list the running
   executable's sha256. Rationale: §67 conditions plus blind listener folder.
7. **Pool input** - Decision: rows derived from lane index files; optional `pool.csv` must equal them (§66 G5).
8. **README hard stop** - Decision: one added line (§66 G6); the three O8 lines byte for byte.
9. **Open**: G7 (15 ms fade-in primary source) stays open; no action.
