# Quickstart: MG-1309

Build through the build token, then run through the test token:

```text
ctest --preset agent-ninja-release -R "^backlog\.cap_0023\.|^core\.workspace_durability_standalone$|^test_workspace_durability$|^core\.composer_quickstart" -j 8
```

Expected:
- `backlog.cap_0023.ac01_warn_project_synced_cloud_folder`: the 8 names flagged, the 4 look-alikes not, and the order with a network path.
- `backlog.cap_0023.ac01_record`: a real store opened in a temporary `...\OneDrive\song` folder has its latest
  durability.verified payload listing `sync_folder`; a local store's payload is unchanged.
- The planted fault (the step skipped) makes both fail. The quick start test passes unchanged. 0 network, 0 USD.
