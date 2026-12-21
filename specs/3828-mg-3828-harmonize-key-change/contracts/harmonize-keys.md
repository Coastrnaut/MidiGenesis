# Contract: keys in `midigenesis harmonize` and `melody.harmonize`

## Command

After the line `progression: ...`, one line is printed when more than one key was used, or when the used key is not the song's first:

```text
keys: C major from bar 1, Eb major from bar 5
```

Bars count from 1; the first entry starts at the melody's first bar. Otherwise the output has no such line. Exit codes are unchanged;
`harmonize.bad_key` also covers a later key.

## Tool

Input and output schema are unchanged. In the same cases the text in `note` ends with
`Keys used: C major from bar 1, Eb major from bar 5.`
