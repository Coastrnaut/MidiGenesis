# Round 7 amendment window 2026-12-07: ledger commands for the lead

These are the ledger steps for the plan changes in [round7-plan.md](round7-plan.md) section 11 and the matching
autocreator.md phase intros. All of them are lead decisions and reversible. Only the lead writes the ledger, from the
main checkout, between gates, after this branch (docs/r7-amendments-1207) is merged. Nothing here was run by the
agent that prepared the branch. It ran only the read-only checks listed at the end.

`mg_ledger` below means `build/windows-msvc/Release/mg_ledger.exe` (run from the repository root). Commands are in
the order to run them.

## What the tools allow (read before choosing)

- **Suffix ids are not ledger ids.** The plan parser (`^#### (MG-\d{3}) — `), the id check in tools/ledger/round.cpp
  (three ASCII digits), `mg_ledger bind` and the premerge folder pattern (`^specs/\d+-mg-(\d+)-`) accept only
  three-digit ids. MG-954b, MG-959b and MG-963b cannot be appended, bound or given a `specs/NNNb-...` folder that the
  tools recognise. Earlier splits took the next free number (MG-869b became MG-870, MG-893b became MG-896). Today the
  only free numbers are MG-994..MG-999, which round7-plan.md reserves for freeze-critical fixes (risk R9).
- **Predecessor edits need an amendment with a new id.** Pending amendment records change predecessors only through
  `predecessor_edits` of an amendment declared in `AMENDMENTS()` (tools/ledger/round.cpp, a build input). The id map
  reader skips an amendment with no ids. `mg_ledger set` has no predecessor option.
- **Notes are compared.** `governance.round6_migration` compares each record's `notes` with the amendment manifest.
  Use `--next` (next_action) or `--divergence`, never `--note`, for these records (the MG-801 lesson, 2bdad2d0d).

So there are two ways forward. Option A is what the plan text on this branch describes and needs no build-input
change. Option B gives real ids and real predecessors, but it spends three reserved ids and changes mg_ledger.

## Option A (recommended now, as written in the plan): next_action notes, parent records cover both parts

The plan text is already merged with this branch. These `set` calls keep each record `pending` and replace only
next_action (and updated_utc). Each text starts with the current value, which is "bind feature and execute actual
SpecKit workflow" for all seven records on main 886720e35.

```
mg_ledger set MG-950 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-910 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.2: the predecessor list is unchanged because a predecessor_edits entry needs an amendment with a new id)"
mg_ledger set MG-954 pending --next "bind feature and execute actual SpecKit workflow; split under cycle-time rule 7 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.1): this record covers the port (evidence.r7_reproduce) and plan sub-id MG-954b, the reproduction-rules tracks layer (evidence.r7_reproduce_tracks, pre-specced tasks T015-T018); recorded pass only on a gate that contains both parts; also waits for MG-950, MG-911, MG-914 and MG-916 (section 11.2)"
mg_ledger set MG-955 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-910, MG-950, MG-954 (both parts) and MG-916 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.2)"
mg_ledger set MG-959 pending --next "bind feature and execute actual SpecKit workflow; split under cycle-time rule 7 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.1): this record covers op new-experiment/freeze and plan sub-id MG-959b, the reproducibility lint scanner (pre-specced tasks T010-T014); recorded pass only on a gate that contains both parts"
mg_ledger set MG-963 pending --next "bind feature and execute actual SpecKit workflow; split under cycle-time rule 7 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.1): this record covers run_experiment.py slim (research.r7_runner_slim, governance.r7_no_duplicate_checks) and plan sub-id MG-963b, studio.py forwarding to mg_evidence op; recorded pass only on a gate that contains both parts"
mg_ledger set MG-965 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-914, MG-917, MG-927 and MG-962 (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.2)"
mg_ledger set MG-985 pending --next "bind feature and execute actual SpecKit workflow; completion takes the WSL trial findings T010, B2 (metric_rhythm.cpp cast), B3 (raw CR bytes in src/orchestration/critique_counterfactual.cpp and tests/core_standalone/mgl_theme_follow_check.cpp) and the GCC warnings in generators, analysis and midi (amendment window 2026-12-07, lead decision, reversible; round7-plan.md section 11.3; other findings go to chores C45-C48); scope and acceptance text unchanged"
```

MG-953 needs no command: its predecessors already are MG-910 and MG-950. MG-960 and MG-964 need none either. They
list MG-954 and MG-959, whose records now pass only with both parts.

Then:

```
mg_ledger validate
mg_ledger lint --base HEAD
mg_ledger evidence
mg_ledger owner-review --write
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8
```

Run the ctest line through the build token, at below-normal priority, as CLAUDE.md says. Commit the ledger,
docs/lab/engineering/reports/feature-evidence.md and docs/lab/engineering/rounds/round2/owner-review.md as one record
commit and push it.

Two things to check after the `set` calls, because the agent could not run them:

- `set` calls `fillStarted`. specs/985-mg-985-mg-core-gcc-clang-part-2 exists on main, so MG-985 may get a
  `started_utc` from its started.json. That is a progress field, not an identity field, but look at the diff.
- The 2026-12-06 next_action edits of MG-785 and MG-769 left `updated_utc` null; `set` fills it. Neither field is
  in the identity set that `governance.round6_migration` compares.

## Option B (if the lead wants ledger ids for the split parts): amendment r7split1207

This spends three reserved ids, so it needs a lead decision that changes round7-plan.md risk R9 and section 3
criterion (4) (MG-997..MG-999 would stay reserved). The template is e6bbd7421 (e44family1206). Run it as one
build-input change on a branch, gated:

1. tools/ledger/round.cpp `AMENDMENTS()`: append
   `{"r7split1207", "2026-12-07", "<provenance: lead amendment window 2026-12-07 (throughput rule 4, cycle-time rule 7): MG-954b, MG-959b and MG-963b become MG-994, MG-995 and MG-996; dependency notes of MG-950, MG-954, MG-955 and MG-965; engineering-only, no research id>", true, {}, "", "", {"MG-994", "MG-995", "MG-996"}, {{"MG-950", {}, {"MG-910"}}, {"MG-954", {}, {"MG-950", "MG-911", "MG-914", "MG-916"}}, {"MG-955", {}, {"MG-910", "MG-950", "MG-954", "MG-916"}}, {"MG-965", {}, {"MG-914", "MG-917", "MG-927", "MG-962"}}}}`.
   Order the added predecessors exactly as here: `applyPredEdit` appends them, and the plan dependency lines must give
   the same set.
2. Update tests/ledger_cpp/expected/extend/64-amend-earlier-missing.txt and 65-amend-unknown.txt, which list the
   amendment names.
3. docs/lab/engineering/rounds/round6/id-map.json: append the matching `amendments` header (`name`, `date`,
   `provenance`, `first` MG-994, `last` MG-996, `count` 3, `research` "none", `predecessor_edits` as in step 1), or
   write it with `mg_ledger round amend apply --amendment r7split1207`.
4. autocreator.md: a phase intro, the three entries `#### MG-994 — ...`, `#### MG-995 — ...` and `#### MG-996 — ...`
   with `**Dependency:**` lines (MG-994: MG-954; MG-995: MG-959; MG-996: MG-963) and their scope and acceptance taken
   from section 11.1, index rows and counts. Add the predecessors of step 1 to the dependency lines of MG-950, MG-954,
   MG-955 and MG-965. Update README counts. Change "plan sub-id MG-954b" and the others to the new ids in round7-plan.md
   and autocreator.md.
5. Rebuild mg_ledger (`cmake --build --preset windows-msvc-release --target mg_ledger`, through the build token), then:

```
mg_ledger amend-round6 --amendment r7split1207 --write-manifest
mg_ledger amend-round6 --amendment r7split1207 --dry-run
mg_ledger amend-round6 --amendment r7split1207
mg_ledger amend-round6 --check-manifest
mg_ledger set MG-960 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-994 and MG-995 (amendment r7split1207: the validator refuses later ids as predecessors)"
mg_ledger set MG-964 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-994 (amendment r7split1207: the validator refuses later ids as predecessors)"
mg_ledger set MG-965 pending --next "bind feature and execute actual SpecKit workflow; also waits for MG-996 (amendment r7split1207: the validator refuses later ids as predecessors)"
mg_ledger set MG-985 pending --next "<as in option A>"
mg_ledger validate
mg_ledger lint --base HEAD
mg_ledger evidence
mg_ledger owner-review --write
ctest --preset windows-msvc-release -R "^(governance|docs)\." -j 8
```

   The implement agents then create specs/994-mg-994-..., specs/995-mg-995-... and specs/996-mg-996-... from the
   moved tasks. The MG-955 edit adds MG-954, and MG-960, MG-964 and MG-965 wait for MG-994..MG-996 through
   next_action.

## Not ledger work in this window

- Wording fixes (round7-plan.md section 3 (e), autocreator.md header): plan prose only. No identity field, no FR or
  SC id. No `mg_ledger wording` is needed, because no feature has passed with this text.
- C45-C48 (Linux chores): chore branches gated like other chores; no MG ids, no ledger records.
- The paper folder move: it lands separately with the C39 repath (chore/paper-moves-eng). Nothing is repathed here.

## Checks the preparing agent ran (read-only)

The results are in the branch hand-back. These were `mg_ledger --root <worktree> validate` and
`governance.round6_migration`'s driver (`tests/repo_check/drivers/r6-277-jobs.cmake` with `MG_RC_ROOT` set to the
worktree and copied binaries). Both ran against the branch's own files, not the main checkout's.
