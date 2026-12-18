# Contract: genre selection

Table `mg.genre_selection/1`: {"schema", "version", "genres": {name: {"dialect", "weights", "weights_version",
"judge_profile", "keymap": manifest id or null}}}.

Selection record (verdict `selection`, factory record `selection`): {"genre", "table_version", "dialect", "weights",
"weights_version", "judge_profile", "keymap", "keymap_sha256"}.

accept.py: `--genre funk|industrial` (single contract and --batch); with --keymap or --keymap-profile: usage error;
contract weights or dialect differing from the genre: verdict error "contract weights W differ from genre G's weights
X" (dialect alike); genre without a keymap: verdict error "genre funk has no pinned kit keymap".

factory post: `--genre-keymap` takes the keymap of the post's dialect's genre; with --keymap: factory.usage; funk:
factory.genre_no_keymap (exit as other factory refusals). The attempt record gains `selection`.
