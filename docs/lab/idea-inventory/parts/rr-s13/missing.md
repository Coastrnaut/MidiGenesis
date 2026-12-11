# Slice rr-s13: missing and partly done ideas

Pin f91f77541. Grouped by the workflow each idea affects. One line of rationale each.

## Generation and AI requests

- R-IDEA-31329 (partly done): Offline album-bible guards with one repair turn. Still needed: motif chord-tone and bar-sum checks, palette role and register width checks and a name deny list on the bible.
- R-IDEA-31333 (partly done): Song-spec guards before plan compile. Still needed: a 32-bar total floor, chorus energy above verse energy and a texture change per section; plan lint covers section and loop lengths only.
- R-IDEA-31337 (missing): Spec conformance diff between the MGL plan and the approved song spec (key, tempo, meter, sections, engines, registers). No code or ledger id found.
- R-IDEA-31339 (partly done): Trimmed model reference for small-context local models. Still needed: context-size-aware trimming; only a reasoning budget or no-think mode exists (MG-625).
- R-IDEA-31341 (partly done): Theme checker with per-theme repair. Still needed: step share, interval entropy, chorus peak above verse and a long-copy check as theme findings; bar, loop and strong-beat rules already exist.
- R-IDEA-31353 (missing): Isolation backends for experimental generators and extensions on macOS and Linux. Today they fail closed outside Windows.
- R-IDEA-31356 (partly done): Probe engine limits in the song's own context before compile. Still needed: section-length probing on the plan's chords; the register is already probed.
- R-IDEA-31319 (partly done): The full-song and album guide and the restore pages are lab-only after the RP-186 trim. Still needed: public pages, or a recorded decision that the lab copies are the user reference.

## Editing and critique

- R-IDEA-31345 (partly done): Accept a critique revision only if a failing fact improves and no other fact leaves its band, keeping the best of at most 3 rounds. Evolve has guard bands (MG-622); the S6 rule is not found.
- R-IDEA-31346 (missing): evaluate.diagnose still flags deviation from the song's typical value, so it flags well-behaved parts. Band-relative facts are needed.

## Hearing and judging

- R-IDEA-31348 (partly done): Pairwise judge guards. Still needed: drop evidence that cites facts not in the input, and report judge-owner agreement after blind A/B.

## Export

- R-IDEA-31305 (missing): Nothing checks that documentation paths named in product messages (DAW checklist, engine-limit errors, exit-code help) still resolve after doc moves.
- R-IDEA-31307 (partly done): The DAW import checklist in every production export still says "pending human validation". Still needed: a dated line naming the observed hosts.

## Other: reading guides, contributing and developer docs

- R-IDEA-31301 (partly done): Standard project files are still missing: CHANGELOG, SECURITY, CODE_OF_CONDUCT, issue and PR templates and CODEOWNERS.
- R-IDEA-31302 (partly done): Stale statements remain in the kept user docs, including the quickstart screenshot placeholders and the export checklist status.
- R-IDEA-31303 (missing): Two ADRs are numbered 0001. The Round 3 workspace ADR should be renumbered as 0009.
- R-IDEA-31304 (partly done): The per-role orchestration design records are not yet merged into one roles page.
- R-IDEA-31313 (partly done): The user manual does not yet label each capability as implemented, experimental, planned or unavailable from the ledger state.
- R-IDEA-31320 (partly done): Prose fact checks read the lab copies, not the public trimmed pages.
