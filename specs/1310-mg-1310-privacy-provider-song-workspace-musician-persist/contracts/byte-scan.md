# Contract: byte scan (MG-1310, test only)

```text
count(bytes, word) = non-overlapping occurrences of the exact byte string `word` in `bytes`
files(song)        = workspace.sqlite + workspace.sqlite-wal (when present), read after close
expected(song, A)  = sum of count(data, A) over blobs rows of kind 'draft'
pass               = count(files, A) == expected(song, A) and count(files, B) >= 1 and B reusable
```

Test `backlog.cap_0024.ac01_erased_words_absent_db_wal` prints "mg1310_erase_bytes: OK" only when the delete case, the
cancel case, the no-draft case (expected 0, found 0) and both planted self-checks behave as stated.
