# Research: Songs of earlier runs stay

## R1 What is checked today

- The real-model tool: after a second run the first song still exists; its bytes and the index are not compared. The index row is compared as text up to the seed.
- The experiment runner: a kept copy under a taken name gets `_2`, but it has the same bytes as the first, so an overwrite would not be seen.
- The older Python runner: after a second run at the same time the first song still exists; its bytes are not compared.

## R2 A different song under a taken name

- Decision: the planted analysis adds one byte to its copy of the song. The writers copy files as they are and never read the notes, so this is enough.
- Alternative: compose a second song (slower, and proves nothing more).

## R3 The model column

- The real-model tool without `--model` uses its default for the local provider, whose name has a slash. The index must hold it with a hyphen.
- The planted analysis keeps one song with the model `m` and one without a model.

## R4 A second run at the same time

- The runner's clock is fixed in the test, so the second run meets a taken folder name and must take `-2`.
