# Quickstart: MG-1365

```
ctest --preset agent-ninja-release -R "^backlog\.cap_0079\.|^core\.proof_e_flow$|^core\.final_turn$|^backlog\.cap_0072\.|^provider\.redirect_relay_all_paths$" -j 8
```

Expected: the fake proxy counts 0 connections for requests to this computer; one `mg.local_share/1` line per brief send; budgeted
requests never exceed what is left.
