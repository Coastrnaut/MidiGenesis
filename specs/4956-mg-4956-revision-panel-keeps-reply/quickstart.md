# Quickstart

Build `mg_studio_tests`, then run offscreen:

```text
ctest --preset agent-ninja-release -R "revision_reply_kept|revision_request_panel|variant_generation_panel|review_hub"
```

Expected: all pass, 0 requests at a real provider.

| Acceptance point | Planted fault | Must turn red |
|---|---|---|
| US1.1, US1.2 | the background step stores nothing | `panelGone`, `songClosed` |
| US1.2 | the studio doesn't hand over the store | `throughTheStudio` |
| US1.3 | a failure isn't stored in the background | `failedWithoutPanel` |
| US1.4 | the panel stores although it is stored already, and shows that error | `panelOpen` |
| US1.5 | the panel doesn't store when the background couldn't | `panelStoresItself` |
| US2.1 | a running request isn't on the list | `notSentTwice` |
| US2.2 | the number stays on the list after the end | `notSentTwice` |
| US3.1, US3.2 | the panel waits for the offline generator | `variantPanelCloses` |
| FR-008 | the panel doesn't wait for a provider's generator | `providerVariantIsWaitedFor` |
