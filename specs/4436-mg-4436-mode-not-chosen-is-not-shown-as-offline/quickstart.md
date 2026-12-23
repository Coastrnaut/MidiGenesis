# Quickstart: A network mode that was not chosen is not shown as Offline (MG-4436)

No provider is contacted; the program behind Claude Code is a stand-in.

```powershell
ctest --preset agent-ninja-release -R "^(test_unchosen_network_mode|test_offline_stops_claude_code|test_local_only_stops_claude_code|test_mg4318_settings_keep_newer|test_studio|test_netpolicy)$"
```

Expected: all pass. Planted faults:

| Patch | Fails |
|---|---|
| `planted-4436-unchosen-shown-as-offline.patch` | `test_unchosen_network_mode`: listSaysNotChosenYet, firstPickIsStoredAndShown, pickStoresOffline; `test_offline_stops_claude_code`: noStoredModeOldRoute |
| `planted-4436-messages-say-offline.patch` | `test_unchosen_network_mode`: messagesNameNoMode; `test_studio` (MG-139 part) |

By hand: start the studio with new settings, open Models, read the list; pick **Offline** and start again.
