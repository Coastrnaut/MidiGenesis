# Research: MG-142

## Qt floor
- **Decision**: keep Qt 6.8.3 on the runner (LTS line) while developing on 6.11.1; fix incompatibilities in code/tests.
- **Rationale**: catches API/behaviour differences the developer machine hides.

## Diagnosis of silent failures
- **Decision**: run each QtTest function in a separate process on failure and print its exit status and output.
- **Rationale**: stdout to a pipe is buffered and lost on a crash; per-function processes localise the failing function.

## Evidence source
- **Decision**: `gh run view --json` fields (databaseId, headSha, status, conclusion, workflowName, url, jobs[].steps[]), recorded verbatim plus a SHA-256 of the raw JSON.

## MusicXML XSD
- **Decision**: no download; sub-gate blocked. Owner action: approve obtaining musicxml.xsd 4.0 (+ imported xlink.xsd, xml.xsd) from the W3C Music Notation Community Group release under the W3C Community Final Specification Agreement, then add a vetted validator test.
