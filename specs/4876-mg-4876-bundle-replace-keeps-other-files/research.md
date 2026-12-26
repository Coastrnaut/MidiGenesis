# Research: MG-4876

- **Decision**: refuse and name the files. **Rationale**: nothing can be lost, and the person knows which file is meant. **Alternatives**: move the files
  into the new folder (two files of one name need a rule, and a failure between the moves splits them); keep the old folder beside the
  new one (piles up large copies).
- **Decision**: decide by the names in the manifest, not by their hashes. **Rationale**: the exporter writes every file through one function that
  enters it in the manifest, `manifest.json` itself excepted. **Alternatives**: hashes too; then a bundle in which `composition.json` was edited could no longer
  be replaced, which MG-1041 allows and tests.
- **Decision**: names are compared exactly. **Rationale**: a file renamed only in upper or lower case is then refused, which is the safe side.
- **Decision**: three system files are left out, by exact name at any depth. **Rationale**: Finder and Explorer write them without the person.
