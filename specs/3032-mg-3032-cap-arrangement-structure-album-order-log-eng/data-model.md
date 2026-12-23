# Data model: MG-3032

- **DecisionRecord**: run, seq, step {kind, evaluation, ...}, prev, hash.
- **Names expected for run N of album A**: run = N; branch = `auto-album/run-N`; track ids = A.tracks ids in order; track branch of id = `auto-album/run-N/<id>`.
- **Naming check result**: "" when every name matches, else the first mismatch.
