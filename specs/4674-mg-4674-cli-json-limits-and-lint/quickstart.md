# Quickstart

```powershell
ctest --preset agent-ninja-release -R "^(core\.campaign_stop|core\.plan_limits|cli\.campaign_stop)$|cap_0255|mgl_lint|test_campaign|test_staged_campaign|test_mgl"
```

By hand: `midigenesis campaign tests/fixtures/campaign_small.json --dir out\camp`, Ctrl+C, then `midigenesis campaign --resume out\camp`.
