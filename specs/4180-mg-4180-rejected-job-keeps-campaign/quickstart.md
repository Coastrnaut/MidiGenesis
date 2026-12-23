# Quickstart: MG-4180

1. `midigenesis campaign tests/fixtures/campaign_rejected_job.json --dir out/c` → exit 6; stderr names job
   `experimental-0` rejected with its codes; `out/c/jobs/synthwave-a/best.mid` and `out/c/jobs/synthwave-b/best.mid`
   exist; `out/c/jobs/experimental-0/result.json` has status `rejected` and no best.mid.
2. `midigenesis campaign --resume out/c` → `ran=0`, exit 6, the same rejected line.
3. With `--max-jobs 2` then `--resume`: the resume runs only the third job.
4. A folder whose `jobs/synthwave-a` is a file → exit 3, the later jobs do not run.
5. `ctest -R "^cli\.mg4180\.|^core\.r6_campaign_guards$|^cli\.campaign_|^cli\.r6_campaign_guard_flag$"`.
