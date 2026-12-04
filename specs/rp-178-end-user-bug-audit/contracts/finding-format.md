# Contract: finding block in an area file

```markdown
### F3-02 [major] Exported MIDI drops the tempo change at bar 9
- Impact: ...
- Reproduction (run|trace): `<exact command>` → observed: `<output excerpt>`
- Expected: ...
- Actual: ...
- Location: src/export/midi_writer.cpp:123
- Fix: ...
- Acceptance test: ... (pass when ..., fail when ...)
- Dedup: new | covered:MG-7xx | covered:chore-smf-key-tempo
```
A checker counts `### F` headings and requires the 8 bullet labels in each block (quickstart step 3).
Leads use `### L<area>-<nn>`; flows are a table `| id | flow | walked | coverage | tests / proposed test |`.
