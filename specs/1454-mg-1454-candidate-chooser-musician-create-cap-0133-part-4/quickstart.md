# Quickstart: MG-1454

Build `mg_studio_tests` (and `mg_core_tests` for `core.approval_inbox`), then run with QT_QPA_PLATFORM=offscreen:
`ctest --preset agent-ninja-release -R "^(gui\.approval_inbox\.replacement_preview|core\.approval_inbox)$" --timeout 900`.
Expected: the disjoint sibling gets a replacement that approves cleanly; the overlapping and locked siblings are refused
with reasons; originals stay listed as stale.
