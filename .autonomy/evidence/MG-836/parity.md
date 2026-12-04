# MG-836 (R6-260) parity record

Run on branch feat/mg-836-repo-check-skeleton after the switch commit 966f2f7d, with the three old Python checks put back
temporarily from main 3f9fc896 (`git show 3f9fc896:scripts/<file>`) and removed again after the run; the first run (before
the switch, same verdicts) recorded full sha256 values, replaced by 16-hex digests so parity records need no pin-manifest
entry.

Old: the Python check (`python -I scripts/<file> [--root DIR]`). New: `mg_repo_check <subcommand> --root DIR` (current tree: plus `--files` with `git ls-files -z --cached --others --exclude-standard`, as the CTest driver does). Executable: `mg_repo_check.exe`. Defect lines are compared sorted.

## active-scope (replaces scripts/scope_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| clean_tree_passes | 0 | 0 | 0 | 0 | yes |
| model_name_in_source | 1 | 1 | 1 | 1 | yes |
| adapter_class_in_header | 1 | 1 | 1 | 1 | yes |
| tokenizer_call | 1 | 1 | 2 | 2 | yes |
| json_data_entry | 1 | 1 | 1 | 1 | yes |
| user_docs | 1 | 1 | 1 | 1 | yes |
| excluded_and_allowlisted_paths_pass | 0 | 0 | 0 | 0 | yes |
| tokenize_prefix_not_a_false_positive | 0 | 0 | 0 | 0 | yes |

### active-scope / current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `active scope clean (3868 files scanned; 3 allowlisted with justification)`  
New last line: `active scope clean (3868 files scanned; 3 allowlisted with justification)`

### active-scope / clean_tree_passes

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `active scope clean (1 files scanned; 3 allowlisted with justification)`  
New last line: `active scope clean (1 files scanned; 3 allowlisted with justification)`

### active-scope / model_name_in_source

Old defect lines:
```text
SCOPE src/x.cpp:1 text2midi
```
New defect lines:
```text
SCOPE src/x.cpp:1 text2midi
```
Old last line: `1 active-scope violation(s) in 2 files scanned`  
New last line: `1 active-scope violation(s) in 2 files scanned`

### active-scope / adapter_class_in_header

Old defect lines:
```text
SCOPE include/midigenesis/y.h:1 neuraladapter
```
New defect lines:
```text
SCOPE include/midigenesis/y.h:1 neuraladapter
```
Old last line: `1 active-scope violation(s) in 2 files scanned`  
New last line: `1 active-scope violation(s) in 2 files scanned`

### active-scope / tokenizer_call

Old defect lines:
```text
SCOPE src/z.cpp:1 detokenize(
SCOPE src/z.cpp:1 tokenizerconfig
```
New defect lines:
```text
SCOPE src/z.cpp:1 detokenize(
SCOPE src/z.cpp:1 tokenizerconfig
```
Old last line: `2 active-scope violation(s) in 2 files scanned`  
New last line: `2 active-scope violation(s) in 2 files scanned`

### active-scope / json_data_entry

Old defect lines:
```text
SCOPE tests/fixtures/extra.json:1 magenta
```
New defect lines:
```text
SCOPE tests/fixtures/extra.json:1 magenta
```
Old last line: `1 active-scope violation(s) in 2 files scanned`  
New last line: `1 active-scope violation(s) in 2 files scanned`

### active-scope / user_docs

Old defect lines:
```text
SCOPE docs/guides/g.md:1 midi-gpt
```
New defect lines:
```text
SCOPE docs/guides/g.md:1 midi-gpt
```
Old last line: `1 active-scope violation(s) in 2 files scanned`  
New last line: `1 active-scope violation(s) in 2 files scanned`

### active-scope / excluded_and_allowlisted_paths_pass

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `active scope clean (1 files scanned; 3 allowlisted with justification)`  
New last line: `active scope clean (1 files scanned; 3 allowlisted with justification)`

### active-scope / tokenize_prefix_not_a_false_positive

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `active scope clean (2 files scanned; 3 allowlisted with justification)`  
New last line: `active scope clean (2 files scanned; 3 allowlisted with justification)`

## edit-paths (replaces scripts/edit_paths_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| clean_tree_passes | 0 | 0 | 0 | 0 | yes |
| missing_file | 1 | 1 | 1 | 1 | yes |
| missing_symbol | 1 | 1 | 1 | 1 | yes |
| unknown_operation | 1 | 1 | 1 | 1 | yes |
| uncovered_change_kind | 1 | 1 | 1 | 1 | yes |

### edit-paths / current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `edit_paths_check: OK (29 paths, 10 change kinds)`  
New last line: `edit_paths_check: OK (29 paths, 10 change kinds)`

### edit-paths / clean_tree_passes

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `edit_paths_check: OK (2 paths, 2 change kinds)`  
New last line: `edit_paths_check: OK (2 paths, 2 change kinds)`

### edit-paths / missing_file

Old defect lines:
```text
ERROR row 'Gone': entry file src/gui/gone.cpp does not exist
```
New defect lines:
```text
ERROR row 'Gone': entry file src/gui/gone.cpp does not exist
```
Old last line: `ERROR row 'Gone': entry file src/gui/gone.cpp does not exist`  
New last line: `ERROR row 'Gone': entry file src/gui/gone.cpp does not exist`

### edit-paths / missing_symbol

Old defect lines:
```text
ERROR row 'Studio undo': symbol DocumentBridge::undo not found in src/workspace/document_bridge.cpp
```
New defect lines:
```text
ERROR row 'Studio undo': symbol DocumentBridge::undo not found in src/workspace/document_bridge.cpp
```
Old last line: `ERROR row 'Studio undo': symbol DocumentBridge::undo not found in src/workspace/document_bridge.cpp`  
New last line: `ERROR row 'Studio undo': symbol DocumentBridge::undo not found in src/workspace/document_bridge.cpp`

### edit-paths / unknown_operation

Old defect lines:
```text
ERROR row 'Studio undo': service operation rewrite is not one of ['checkpoint', 'cleanupCandidates', 'commit', 'create', 'createBranch', 'promoteCandidate', 'restore']
```
New defect lines:
```text
ERROR row 'Studio undo': service operation rewrite is not one of ['checkpoint', 'cleanupCandidates', 'commit', 'create', 'createBranch', 'promoteCandidate', 'restore']
```
Old last line: `ERROR row 'Studio undo': service operation rewrite is not one of ['checkpoint', 'cleanupCandidates', 'commit', 'create', 'createBranch', 'promoteCandidate', 'restore']`  
New last line: `ERROR row 'Studio undo': service operation rewrite is not one of ['checkpoint', 'cleanupCandidates', 'commit', 'create', 'createBranch', 'promoteCandidate', 'restore']`

### edit-paths / uncovered_change_kind

Old defect lines:
```text
ERROR change kind merge has no edit path in docs/lab/engineering/rounds/round3/architecture/edit-paths.md
```
New defect lines:
```text
ERROR change kind merge has no edit path in docs/lab/engineering/rounds/round3/architecture/edit-paths.md
```
Old last line: `ERROR change kind merge has no edit path in docs/lab/engineering/rounds/round3/architecture/edit-paths.md`  
New last line: `ERROR change kind merge has no edit path in docs/lab/engineering/rounds/round3/architecture/edit-paths.md`

## artwork (replaces scripts/artwork_check.py)

| Case | Old exit | New exit | Old defects | New defects | Equal |
|---|---|---|---|---|---|
| current-tree | 0 | 0 | 0 | 0 | yes |
| clean_tree_passes | 0 | 0 | 0 | 0 | yes |
| image_under_src | 1 | 1 | 1 | 1 | yes |
| extra_icon | 1 | 1 | 1 | 1 | yes |
| missing_icon | 1 | 1 | 1 | 1 | yes |
| foreign_paint | 1 | 1 | 1 | 1 | yes |
| wrong_grid | 1 | 1 | 1 | 1 | yes |
| missing_title | 1 | 1 | 1 | 1 | yes |
| embedded_link | 1 | 1 | 1 | 1 | yes |

### artwork / current-tree

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `artwork check: 1207 source files scanned, 16 original icons, 0 defects`  
New last line: `artwork check: 1207 source files scanned, 16 original icons, 0 defects`

### artwork / clean_tree_passes

Old defect lines:
```text
```
New defect lines:
```text
```
Old last line: `artwork check: 2 source files scanned, 1 original icons, 0 defects`  
New last line: `artwork check: 2 source files scanned, 1 original icons, 0 defects`

### artwork / image_under_src

Old defect lines:
```text
ERROR sources: src/gui/logo.PNG is an artwork or resource file
```
New defect lines:
```text
ERROR sources: src/gui/logo.PNG is an artwork or resource file
```
Old last line: `artwork check: 3 source files scanned, 1 original icons, 1 defects`  
New last line: `artwork check: 3 source files scanned, 1 original icons, 1 defects`

### artwork / extra_icon

Old defect lines:
```text
ERROR icons: stray.svg is not a token icon
```
New defect lines:
```text
ERROR icons: stray.svg is not a token icon
```
Old last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`  
New last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`

### artwork / missing_icon

Old defect lines:
```text
ERROR icons: stop.svg named in tokens.json is missing
```
New defect lines:
```text
ERROR icons: stop.svg named in tokens.json is missing
```
Old last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`  
New last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`

### artwork / foreign_paint

Old defect lines:
```text
ERROR icons: play.svg paints with #ff0000 (only currentColor)
```
New defect lines:
```text
ERROR icons: play.svg paints with #ff0000 (only currentColor)
```
Old last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`  
New last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`

### artwork / wrong_grid

Old defect lines:
```text
ERROR icons: play.svg does not use the 16x16 grid
```
New defect lines:
```text
ERROR icons: play.svg does not use the 16x16 grid
```
Old last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`  
New last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`

### artwork / missing_title

Old defect lines:
```text
ERROR icons: play.svg is not titled as a MidiGenesis original MG-312 icon
```
New defect lines:
```text
ERROR icons: play.svg is not titled as a MidiGenesis original MG-312 icon
```
Old last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`  
New last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`

### artwork / embedded_link

Old defect lines:
```text
ERROR icons: play.svg embeds or links other content
```
New defect lines:
```text
ERROR icons: play.svg embeds or links other content
```
Old last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`  
New last line: `artwork check: 2 source files scanned, 1 original icons, 1 defects`

## Result

All cases equal: yes
