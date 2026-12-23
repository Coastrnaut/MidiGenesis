# Quickstart: MG-4149

`ctest --preset agent-ninja-release -R "^ai\.(name_list|plan_artist_scan)$|cli\.studio_song_(name_list|launch)|refused_plan_view|ai_song_flow|long_plan|consent"`: all pass.

By hand:

1. Write an invented name into `name-list.txt` in the settings folder.
2. Ask an AI for a plan in the studio. The status line tells that 1 name is checked.
3. Run `midigenesis_ws studio song create` with a scripted answer that holds the name in its title: the plan is refused.
4. Save the file as UTF-16 and ask again: the studio names the file and asks nothing.

Contract: [contracts/name-list.md](contracts/name-list.md).
