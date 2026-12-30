# Quickstart: MG-5361

From a built tree:

```text
ctest --preset agent-ninja-release -R "^(test_local_detect|test_ai_settings_page|test_unchosen_network_mode|governance.connection_sites)$"
```

Expected: all pass. By hand: choose **Models > Network mode > Offline**, open the AI settings and press **Detect**. The page says that Offline is the
reason, and LM Studio's log shows no request. Choose Local only and press Detect: the look runs.
