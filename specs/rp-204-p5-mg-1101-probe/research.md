# Research: RP-204

## D1. The protocol of record

- Decision: the lead's `docs/lab/engineering/runs/p5-protocol.md` at main beedadd2d (18:01 EST), blob sha256
  6b5b274e0d5ef5f8d7205e2c0b69a319b78be7a8d73616f0cafc4da2b129bf8f (identical to the lead's tmp copy). Order file
  sha256 f2b3e1f1ab5cafef805bb0cb046411e56db6402441cdfac9f9b1aeeea02c140c (main and tmp identical).
- Rationale: one home per file (owner 2026-12-10 15:14); the lead owns protocols and drivers.
- Alternatives: a research copy of the protocol (rejected: two homes).

## D2. Funding line

- Decision: verify the protocol's §2 text: the probe is "not run (no entry point in any built binary)", its 0.01 stays
  inside the 5.00 and is held unspent (send ceiling S0 + 4.99). The 5.00 is O's cap 300 + 5 (owner "Yes, 300 -> 305",
  steer.md at 93335f23b, 13.R10 §1.3) on key 5.
- Rationale: CR-24 asks for "protocol sha with the probe's funding stated".

## D3. No-send test evidence

- Decision: record the driver `p5-run.sh` and test `p5-run-test.sh` sha256 and every `k5-p5-test*` log's sha256 and
  summary lines only. GO-ready only for a lead-named log with "0 failed" and no FAIL line.
- Rationale: GO condition per commit 4ad6ce480's subject line ("GO on driver sha + passing no-send test"); the rulings
  file itself is not read.

## D4. Grep receipt

- Decision: `grep -n "P5"` over `docs/lab/paper/manuscript.md`, `docs/lab/paper/technical-report.md` and
  `docs/lab/research-review-audit/agents-1210b/b105/part-1-design-v6.*.md`; each hit classified (mention vs value).
- Rationale: FR-006; files named in spec Assumptions. A final receipt repeats it after P5's ENDED mark.
- Alternatives: whole docs/lab grep (rejected: lane review notes legitimately discuss P5 and are not RC1 or study text).

## D5. MG-1101 predecessor

- Decision: MG-1101 is pending on round8/integ-next (protocol §2); the probe is "not run". The predecessor is satisfied
  for this check as a stated process fact; a later probe needs its own protocol amendment.
