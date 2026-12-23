# Contract: `mg_evidence brief generate` and `brief check`

`brief generate --seed HEX64 --k N --grammar-sha256 HEX [--out FILE] [--json]` -> exit 0, mg.brief.generate/1.
Refused (exit 7): evidence.brief.grammar_unknown, evidence.brief.seed, evidence.brief.k. `--out` refuses an existing file.

`brief check --brief FILE [--seed HEX64 --k N] [--json]` -> exit 0, mg.brief.check/1 (pass true or false).
Rules: V1-V8 of grammar v3 section 5; V7 only with --seed and --k. Never runs V9, copying or artist-imitation.
