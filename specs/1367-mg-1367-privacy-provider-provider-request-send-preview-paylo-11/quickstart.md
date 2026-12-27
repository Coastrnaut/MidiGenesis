# Quickstart: MG-1367

```
ctest --preset agent-ninja-release -R "^backlog\.cap_0081\.|^ai\.call_identity$|^governance\.network_census$" -j 8
```

Expected: the offline walk shows no counter change in 8 states; 0 timing words; one key-check entry per check;
events equal network objects with no gap; the call identity check passes. GUI tests run with QT_QPA_PLATFORM=offscreen.
