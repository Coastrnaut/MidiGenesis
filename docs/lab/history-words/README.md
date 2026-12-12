# History words

This folder is the one home for the word lists and allow-lists used by the check for "round" wording (RP-233 for research; MG-1184..1192 for engineering).

- `research-terms.txt`: the 27 plain words, each matched as a whole word.
- `research-allow-list.tsv`: three columns, `kind`, `value` and `reason`. It covers research-owned docs/lab, outside docs/lab/engineering.
- Allowed reasons:
  - research's reasons: `literature-review-round`, `dated-record`, `registration`, `frozen-name`, `hash-pin`, `gated-spec`, `parked` and `this-inventory`;
  - `kept-name` (also used in engineering's list): a product option (`--rounds`) or an English phrase with another meaning ("a value that rounds onto a threshold");
  - "round-level" and "round level" are `frozen-name`: rule RL-1 of the frozen decision rules uses the term;
  - accepted for engineering's rows (2026-12-10): `dated-block` (a dated block inside a living file), `frozen-record` and `check-name`.

A file listed here keeps its wording on purpose. Every other live mention gets reworded.
