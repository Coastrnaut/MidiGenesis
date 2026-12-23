# Quickstart: MG-3299

After the shared build (offscreen):

```
ctest --test-dir <build> -C Release -R "^backlog\.mg3299\.ac0[1-7]_" -V
```

Expected: the two AC-1 names pass unchanged; each of AC-2..AC-7 passes and its planted copy is caught; cli.r6_studio_analyze_seeds and test_keyboard_action_map pass unchanged.
