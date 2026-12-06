# Research: Desktop-app operator walkthrough

- Decision: desktop app first, terminal form beside each step. Rationale: the owner works in the Code tab (prompts.md
  #r6-197 Q1). Alternative: CLI-only guide, rejected.
- Decision: parse, do not execute, the walkthrough. Rationale: no live LLM session is needed and the check stays offline
  (Q2); the commands are the ones MG-810's commands check already accepts. Alternative: a scripted session, rejected as
  slow and redundant with MG-752's driver.
- Decision: reuse the wrapper's tables by import. Rationale: one source of truth for verbs and options; the MG-810 check
  does the same. Alternative: a copied verb list, rejected (drift).
- Decision: negated lines are not no-settings findings. Rationale: the doc must be able to say "nothing is installed".
- Basis: Pineau et al. 2021, arXiv:2003.12206 (complete, runnable procedures).
