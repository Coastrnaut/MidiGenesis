# rr-s19 missing and partly done ideas (docs/lab/round6/prompts.md at f91f77541)

## Import and export
- R-IDEA-31988 (missing): MusicXML re-import. Export exists, but no reader does, so a score cannot round-trip through notation software.

## Generation and AI providers
- R-IDEA-31990 (missing): real Claude or loopback Qwen from the scriptable studio CLI. The CLI still refuses with studio.provider.unavailable_in_cli.
- R-IDEA-31993 (partly done): model repair of plan faults inside the autonomous loop. Plan-repair prompt turns exist for AI plan writing, but the loop only reports plan faults.
- R-IDEA-31996 (partly done): boundary-aware melody and transition modes on by default. The modes exist as opt-in; no default decision is recorded.

## Editing and collaboration
- R-IDEA-31997 (missing): rebase stale but non-conflicting edits. Today every stale base is refused, even when the edit touches nothing that changed.

## Research and evidence
- R-IDEA-31994 (missing): FOLLOW HARMONY engine-dependency ablation. The E02 ablation kinds keep the clause, so its effect on the notes is unmeasured.
- R-IDEA-31989 (partly done): cross-platform realisation and power-cut recovery arms. Linux and macOS builds exist, but no registered comparison or power-loss arm does.
- R-IDEA-31992 (missing): a detached owner-key signature on the evidence bundle. Bundles are hashed, not signed.
