# Contract: message of a refused limit

`<what> exceeds <its> limit: <actual> <unit>, limit <limit> <unit> at offset <N>`; for events the actual value is `at least <limit + 1>`, because the reader stops there. `io.too_large` has no
offset. The Studio writes: `Not imported: <file> is over a limit for MIDI files: <message>. The song is unchanged.` with the code `import.over_limit`.
