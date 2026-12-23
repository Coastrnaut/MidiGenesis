# Quickstart: MG-4138

Build `midigenesis` (the integration drop or `--target midigenesis`), then:

```powershell
ctest --preset agent-ninja-release -R "^cli\.campaign_seed$|^cli\.campaign_|^core\.r7_campaign_identity$" --output-on-failure
```

Expected: cli.campaign_seed prints `campaign_seed: OK` (four parts, two planted faults rejected); the MG-129 campaign tests
and core.r7_campaign_identity pass with their pins unchanged. Contract: [contracts/campaign-seed.md](contracts/campaign-seed.md).
