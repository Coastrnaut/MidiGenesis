# Contract: resources manifest and embed (MG-1018)

## CMake function
`mg_embed_resources(TARGET <target> MANIFEST <file> OUT <dir>)`: validates the manifest (data-model.md), then writes
the three generated sources into `<dir>` and adds them to `<target>`; registers the manifest and every listed file as
configure dependencies. On any error: one `FATAL_ERROR` listing every problem line, nothing written.

## Script mode
`cmake -DMANIFEST=<file> -DROOT=<dir> -DOUT=<dir> -P cmake/MidiGenesisResources.cmake`
Exit 0 and prints `resources: OK (<n> rows)` after writing the generated sources into OUT; non-zero with the problem
lines otherwise (OUT untouched).

## Build record
`mg_evidence build-record` treats every path under `resources/` as a build input, plus the three MG-769 amendment-001
docs paths for older revisions.

## Prompt kit
`Result<const PromptEntry*> requirePrompt(std::string_view id, int version = 0)`; error code `orch.prompt.unknown`.
