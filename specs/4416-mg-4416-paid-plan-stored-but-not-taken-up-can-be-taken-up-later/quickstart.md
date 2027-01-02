# How to check it

By program (stand-ins only), from the slot root after a build:

    ctest --preset agent-ninja-release -R "^(core\.mg4416\..*|core\.mg4363\..*|core\.r6_studio_song_.*|cli\.r6_studio_song|test_ai_song_flow|backlog\.mg_4416\.ac0[1-4])$"

By hand, with a mock provider and a small disk (or the check's failing store):

1. `studio song create --brief B.json --project P --provider mock:S.json` while the disk is full after the plan: the error says that the plan is stored and names `--resume`.
2. `studio song status --project P`: a paid plan waits, with its ID.
3. The first command with `--resume --abandon-uncertain`: exit 7, both ways are named, no request.
4. The first command with `--resume`: the song is made; `calls` 0.
