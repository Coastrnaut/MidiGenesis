# Data model: hashes of a folder

The formats stay. Lines are sorted, paths use `/`.

| Hash | One line for each | Line |
|---|---|---|
| run's inputs | file | `<sha256>  <path>`, no end of line after the last |
| kit run | file | `<path>` tab `<bytes>` tab `<sha256>` |
| cell's workspace | file or folder | the same; a folder is `<path>` tab `dir` tab `-` |
| experiment scripts | file | `<sha256 with CRLF as LF>  <path>` |
| stage outputs, release outputs | file | JSON object: path to sha256 |

Rule: a hash exists only for a listing that came to its end and files that could all be read.
