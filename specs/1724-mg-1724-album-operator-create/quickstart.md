# Quickstart: MG-1724

Build midigenesis_ws and run `ctest --preset agent-ninja-release -R "^backlog\.cap_0265\."`. Expected
`studio_album_create_tracks: OK`. By hand: `midigenesis_ws import song.mgl --into P`, then
`midigenesis_ws studio album create --project P --title Demo --keys C_major,A_minor --tracks 4 --json`.
