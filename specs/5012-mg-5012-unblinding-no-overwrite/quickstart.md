# Quickstart: MG-5012

Run in a shared build (no build of the builder's own):
`ctest --preset agent-ninja-release -R "^listen\.cli_unblind$" -j 8 --timeout 900`

It makes a made-up packet and made-up sheets in the build's scratch folder and checks: a second different sheet refused
naming results.csv with both files unchanged; a counts-only folder refused naming counts.json with no results.csv
written; the same sheet again succeeds with `written: false`; `--save-as second` keeps both results; a different result
under `second` refused; a bad name refused with listen.usage. Plants: C:/GIT/MidiGenesis-tmp/spec-handover/mg-5012/.
