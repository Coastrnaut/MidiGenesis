# Quickstart: MG-1128 (after the experiments; never on the frozen build)

1. Build Release through the build token, then run `ctest -R "llm_song_plan|real_validation"` through the test token.
2. A1: mock aisong with `--plan-max-tokens 16000 --max-tokens 4096`: plan requests carry 16000, role requests 4096.
3. A2/A3: scripted max_tokens stop then completion: proposed after 2 sends; shortfall: 0 continuation sends,
   `budget.tokens` once; uncertain continuation: 0 resends after resume.
4. A4: each scripted stop gives one code; result.json has `schema: mg.real.aisong/1` and every new field.
5. L1-L2 only under an owner-approved cap; otherwise recorded not run.
