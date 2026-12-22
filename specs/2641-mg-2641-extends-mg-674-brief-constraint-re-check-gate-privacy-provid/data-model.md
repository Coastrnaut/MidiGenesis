# Data model: MG-2641 part 1

- Delivered song: `smfToComposition(readSmf(writeSmf(compositionToSmf(song, V3))))`.
- Model assertion: the declared key of the revision and a "kept" claim string; not an input of the re-check.
- Re-check result: MG-674 RecheckResult (fields tempo, metre, key, length, sections; broken list).
