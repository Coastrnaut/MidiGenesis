# Data model: MG-4754

- **Named file**: what the person calls it (`--out`, `the input file`, `the file for port 2`) and its path.
- **Output file**: path, content, and whether a `.bak` of the earlier file is kept (project files only).
- **States of an output file while a set is written**: prepared beside its target; in place; put back. A set ends with every file in
  place, or every file as before, or a message that names each file's state.
