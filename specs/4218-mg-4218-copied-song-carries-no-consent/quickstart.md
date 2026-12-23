# Quickstart: MG-4218

Build only the needed targets, then:

```
ctest --test-dir build/windows-msvc-ninja -C Release -R "^(cli\.consent_place|cli\.r6_consent_single_store|backlog\.r8_170\.ac01|governance\.r6_cli_parity|cli\.r6_parity_execute)$" -j 8
```

`cli.consent_place` prints one line per way (C1, C2, C4, C5, C6, save, reopen, old consent) and the planted fault
line `planted fault (a check that ignores the place lets the copy through): caught`. `cli.r6_consent_single_store` prints
`place: a file system error is an unreadable place (studio.consent.place), a missing file is not`.
