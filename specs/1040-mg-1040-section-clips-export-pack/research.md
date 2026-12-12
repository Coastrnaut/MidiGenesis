# Research: MG-1040
## R1 Crossing-note policy
- Decision: cut at the clip end and report (planning note open question 4); pickups excluded and listed.
- Alternatives: carry full length (breaks loops, stuck notes past the loop end); write pickups at local 0 (fabricates notes).
## R2 Conductor in a clip
- Decision: state at the start collapsed to local 0, changes inside kept; markers before the start dropped, markers
  inside kept.
## R3 Where clips live
- Decision: the production folder (producer pack); `clips/<safe name>/` mirrors `stems/` naming.
## R4 Oracle and parity
- Finding: `governance.r6_oracle_smf_parity` matches production output with patterns (`files=[0-9]+`), so extra
  clip files do not break it; the oracle's version text changes to "want 1, 2 or 3" only on failure paths not pinned
  by the baseline (checked at implement; if pinned, keep the old text for v1/v2 and add v3 separately).
## R5 Exposure
- Decision: library option and test tool now; CLI `--clip` and the Studio dialog later (F22/F23 default).
