# rr-s12 missing and partly-done ideas (pin f91f77541; paper v2 RC1 drafts, reproduction and RP-031 files, validation report, lab parameter sweep)

All rows are dup-of earlier inventory rows; this slice re-read the files and re-checked status at the pin.

## Generating songs with Claude
- R-IDEA-31203 (partly done): the final tools-off turn at the loop limit (MG-1101) is in code, but the frozen RC1 build lacks it and no decision on the default limit exists until the T1b verdict.
- R-IDEA-31204 (partly done): role answer length, role tool turns and a session output total exist only on the reserve build; main has one per-role output budget.
- R-IDEA-31221 (partly done): the studio command line still refuses cloud providers, so scripted Claude songs go through the test tool only.
- R-IDEA-31229 (partly done): chord-aware lead engines exist, but no preset tuned to the sweep's target band (chord tones on strong beats with a balanced step and leap mix).

## Recovering and trusting what ran
- R-IDEA-31205 (partly done): the served model is recorded per call, but a remote reply from a model other than the pin is not flagged in the song record.
- R-IDEA-31210 (partly done): plan replay exists, but nothing tells the person that the seed fixes only realisation and not the model's answer.
- R-IDEA-31211 (partly done): resume refuses uncertain requests, but has no done check on output already on disk and no person-started whole-song rerun that keeps attempt 1.
- R-IDEA-31217 (partly done): Linux and macOS builds pass, but no cross-platform notes golden or guard against unordered output order.
- R-IDEA-31226 (partly done): songs are kept with a sha256 index, but no command re-checks an index.
- R-IDEA-31227 (partly done): only the research driver hashes the executable per invocation; product tools do not record it.

## Cost and time records
- R-IDEA-31207 (partly done): latency per call exists; time to first token, server timing and connection reuse are not recorded.
- R-IDEA-31212 (partly done): no person-facing split of billed and booked spend.

## Run tooling
- R-IDEA-31222 (partly done): bench has a fixed arm loop, no seeded per-brief order.
- R-IDEA-31223 (missing): connect without --preflight ignores the key ring (keyfile.path_empty).
- R-IDEA-31224 (missing): aisong dry run does not apply the real run's required --work check.

## Paper and research tooling
- R-IDEA-31200 (missing): no tool fills the 486 paper tokens or reports unresolved ones.
- R-IDEA-31201 (partly done): repo_check has forbidden-wording checks, but none bound to the RC1 list and label rule.
- R-IDEA-31220 (missing): the sections 5-7 draft names the retired Python reproduce command instead of mg_evidence reproduce.
- R-IDEA-31228 (partly done): ten counted literature links still lack a review.
- R-IDEA-31231 (partly done): the lab sweep scripts are still Python; the compared retirement step has no id.

## Research questions
- R-IDEA-31215 (missing): findings of the single-agent versus multi-agent contrary sources are not recorded.
- R-IDEA-31216 (missing): adherence is not reported by the number of constraints a brief stacks.
