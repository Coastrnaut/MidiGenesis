# Quickstart: MG-4135

`ctest --preset agent-ninja-release -R "^(composer\.brief_genre|cli\.brief_genre|composer|test_brief_panel)"`: all pass.

By hand: a brief file `{"schema": "mg.composer.brief/1", "prompt": "a song", "genre": "rock"}` composes with
`midigenesis_ws compose DIR --brief FILE --rounds 0`; `"genre": "polka-trance"` is refused with the list.
