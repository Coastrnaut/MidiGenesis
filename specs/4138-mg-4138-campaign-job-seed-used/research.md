# Research: MG-4138

## R-1 Is a new file version in proportion?

- Decision: yes, version 2 is added.
- Rationale: today campaignFromJson refuses any version other than 1 (src/evolution/campaign.cpp:250,
  `campaign.bad_version`, exit 4 through campaignExit in src/cli/main.cpp:1489), so no version 2 file can exist yet and
  nothing breaks. The parser is shared; version 2 differs only in refusing a seed and in leaving the seed out of what it
  writes. The checkpoint (:344) and report (:360) keep their own version 1.
- Alternatives: making `seed` count in version 1 (changes the pinned bytes, ruled out by the lead); refusing `seed` in
  version 1 (breaks campaign_small.json and the pins).

## R-2 Why the seed has no effect

- Decision: keep the cause; name it.
- Rationale: execute() sets the evolution seed from the job's evolutionSeed (campaign.cpp:153), and generateBatch sets each
  candidate's request seed to baseSeed + i*7919 (src/evolution/evolution.cpp:35), so the request's seed is overwritten.

## R-3 How "seed given" is detected

- Decision: at parse time, a job gives `seed` when its shorthand object has the key `seed` or its `request` object has the
  key `seed`.
- Rationale: requestToJson always writes `seed` (src/export/package.cpp:789), so a version 1 copy campaign.json read on
  resume names the note for every job; the note is still true. A version 2 copy is written without it (data-model).

## R-4 Where the note goes

- Decision: `notes` in campaign_report.json, only when not empty; the CLI prints each as "campaign note: <text>" on
  standard error after the run (both the first run and `--resume`).
- Rationale: the report is not pinned; cmake/campaign.cmake copies a fixed key list from the report (status, stopReason,
  jobsCompleted, jobsTotal, jobsRunThisSession, resumed, session, totals), so tests/repo_check/r6-288 is unaffected.
  Standard output keeps its one `campaign status=` line, matched by cli.campaign_interrupted and cli.campaign_resume.

## R-5 Which exit code for the refusal

- Decision: `campaign.seed_ignored`, exit 5 (campaignExit's default for validation codes).
