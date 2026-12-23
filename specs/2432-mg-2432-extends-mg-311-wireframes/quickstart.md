# Quickstart: MG-2432

After a build with the Qt studio (shared round), offscreen:

```
ctest --test-dir <build> -C Release -R "^backlog\.r8_159\.ac0[12]$" -V
```

Expected: ac01 reports 13 of 13 rows at 1280x720 and at 1920x1080 and the planted copy refused; ac02 reports the kept drag landed as one undo step, five ending cases ended with nothing applied, and the planted copy failing the kept case. Both need `QT_QPA_PLATFORM=offscreen` (set by the registration).
