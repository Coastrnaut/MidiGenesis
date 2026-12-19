# Quickstart: Translation fidelity test set

1. Build mg_evidence and mg_evidence_fidelity_test (Release, agent presets).
2. Run the planted cases: `ctest -R "^evidence\.fidelity_"`. Expect 16 category cases each classified as planted, and 7 normalisation cases lossless.
3. Make the member lists in MidiGenesis-tmp: `mg_evidence fidelity-members --definition …/research-fidelity.md --set-a factory.tsv --set-b-corpus corpus.tsv --out-dir C:/GIT/MidiGenesis-tmp/fidelity-run/members`.
4. Run of record: only on a gated drop containing MG-3712 and MG-3714 (both sets need the importer). Record the gated binary's sha256, then run `fidelity-run`, then `fidelity-report`. Commit report.json's aggregates and hashes only.
