# Data model: MG-1719

- **Usage text**: stderr of `midigenesis mgl` from the line after `usage:` to the end; each line starts with two spaces.
- **README block**: lines between the first fence after `### Commands` and its closing fence.
- **Equal**: same line count and, for every i, usage[i] minus two leading spaces == block[i].
