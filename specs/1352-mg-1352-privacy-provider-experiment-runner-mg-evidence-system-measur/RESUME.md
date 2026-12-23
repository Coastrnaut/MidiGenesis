# Resume: MG-1352 (slot 2, branch feat/r7-g011-privacy)

Stage: implement. Written: tools/evidence/refusal_classes.cpp (compiled once alone with the slot's flags, 2026-12-22
20:15 EST, no warning), the shared-list lines, tests/evidence/refusal_classes/refusal_classes.cmake, its registration and
honesty entry. Open: T009 (build mg_evidence in the combined build, run the targeted regex, interface-index check,
test-honesty, cmake-script-policy) and T010 (converge). Deviation noted for review: the 13 kinds of T005 sit in two
logs, because a content refusal ends a song and a second dispatch after it is refused by design (FR halt check).
Delete this file at T010.
