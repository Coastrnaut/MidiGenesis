# Research (MG-1834)

- Decision: build the format-1 file from the embedded migrations and copy the source rows into its columns. Rationale:
  it is exactly what format 1 can hold, uses only checked-in DDL, and reuses MG-352's fixture approach. Alternative:
  committing an old binary database (rejected: opaque fixture, hash churn).
- Decision: SMF bytes from the default exporter (compositionToSmf V3 + writeSmf). Rationale: the file a person gets.
- Decision: "second machine" = another root folder in the same process. Rationale: no second computer in tests; paths
  differ, which is what portability depends on (MG-353 stores no absolute paths).
- Decision: flip a byte inside the stored song data of the archive. Rationale: the checksum must catch it (MG-353/354).
