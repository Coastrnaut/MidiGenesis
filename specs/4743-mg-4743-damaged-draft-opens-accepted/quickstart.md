# Quickstart: check a song with a damaged draft

Build `mg_core_tests` and `mg_studio_tests`, then:

1. The window on a real song file: `ctest -R "^backlog\.mg_4743\."` (offscreen). Each case damages the stored bytes of a draft in a song folder of its own, opens the studio on it, and compares the music, the editor, the warning and the file's bytes.
2. The words of the damage report: `ctest -R "^core\.damage_context$"`.
3. A start mark on a damaged draft: `ctest -R "^backlog\.mg_5220\.(ac05_damaged_text|start_mark_hides_nothing)$"`.
4. Records over a damaged text, and rejections under a start mark: `ctest -R "^core\.(workspace_checkpoint_standalone|rejection_sources)$"`.
5. What must not change: `ctest -R "^backlog\.(mg4049|mg_4387|mg_5220|mg4749)\."`.

The words are listed in [contracts/unreadable-drafts.md](contracts/unreadable-drafts.md).
