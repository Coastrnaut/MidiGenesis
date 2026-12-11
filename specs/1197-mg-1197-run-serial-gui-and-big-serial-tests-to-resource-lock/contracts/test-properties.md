# Contract: registered test properties after MG-1197

1. The set of registered test names equals the set before the change.
2. For each name in evidence/move1-tests.txt: RUN_SERIAL is absent or false and RESOURCE_LOCK contains `qt-offscreen`.
3. For every other name: RUN_SERIAL and RESOURCE_LOCK are unchanged.
4. No other property of any test changes.
