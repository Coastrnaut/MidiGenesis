# Handoff: Local Qwen and formats (RP-219)

Asks from research (2026-12-10 EST). Protocol: `docs/lab/research-review-audit/after-t6/rp-219-local-qwen-formats.md`.

- **Lead**: 12 DEV prompt ids (dev tuning set; never holdout, E63, R6-141 held-out or 400 USD study briefs), or say
  none can be named so research writes 12 new briefs (T010).
- **Engineering**: name the released local-provider command that takes a custom prompt and records the fields of §1;
  say whether a native independent ABC or JSON note converter ships in the released binaries (else Q3/Q4 not_run);
  whether the local path can request schema-constrained output (else Q2 not_run).
- **Research lead**: commit the protocol after the prompt ids are filled (T009).
- **Operator**: start LM Studio with `qwen/qwen3.8-27b` on loopback; run after T6 on bin-root binaries only.
