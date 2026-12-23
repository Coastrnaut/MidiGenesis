# Quickstart: The tooltip of Offline says what is true (MG-4438)

No provider is contacted and no real program starts.

```powershell
ctest --preset agent-ninja-release -R "^(test_unchosen_network_mode|test_mg4318_settings_keep_newer|backlog.r8_082.ac01)$"
```

Expected: the case `tooltipsNameTheBatchThatGoesOn` passes. With `planted-4438-old-promise.patch` (the old text of **Offline**) and with
`planted-4438-local-only-silent.patch` (**Local only** without the sentence) exactly this case fails.

With `planted-4438-page-old-promise.patch` exactly `receiverFollowsTheProvider` and `backlog.r8_082.ac01` fail.

By hand: choose **Offline** as AI provider in Models and read **What is sent and to whom** in the AI settings. Then: open Models, open the list **Network mode**, rest the pointer on **Offline** and on **Local only**.
