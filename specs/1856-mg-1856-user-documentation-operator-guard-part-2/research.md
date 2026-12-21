# Research: MG-1856

## Where the tags live
Decision: words in the fence info string (```` ```console mg-verify host=windows,linux,macos ````). Rationale: the first
word stays the language for rendering; `mg-verify` already lives there. Alternatives: a comment line inside the block
(rejected: it would print in the rendered page).

## Which blocks count as commands
Decision: fenced blocks with a line whose first word (after an optional `$ `) is a product console tool. Rationale: the AC
names product-tool console commands; inline spans are prose. Alternatives: every `$ ` line of any program (rejected:
build commands are MG-3784, test harness real runs need the network by design).

## Running on the right host
Decision: CMake passes the host; blocks for other hosts are counted, not run. Rationale: platform seams, no `_WIN32`.

## Plain-text examples found
| Page | Block | Outcome |
|---|---|---|
| engines | `midigenesis aliases --resolve` | run example (output matches today) |
| engines | strategies/preview, pipeline, judge flip synopses | usage synopsis |
| professional | midi-export synopsis | usage synopsis |
| professional | song-marks exports | run example after generating a song; `midigenesis studio export` (exit 2) corrected to `midigenesis_ws studio export --out daw` (the folder must exist) |
| professional | score-check | run example after generating a song; output shown with `...` |
| professional | lanes list/copy/export | run example after generating a song |
