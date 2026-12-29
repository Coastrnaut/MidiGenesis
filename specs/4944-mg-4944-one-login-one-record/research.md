# Research: MG-4944

- **Decision**: the real path from the system (`QFileInfo::canonicalFilePath`) when the folder exists, else the cleaned absolute path. **Rationale**: links, short names and `..` lead to one path. **Alternative**: only cleaning the text; it misses links.
- **Decision**: letter case is dropped on Windows only. **Rationale**: there one folder answers to every case. On Linux two folders can differ in case only, and joining two logins would let a reading of one end a hold of the other. macOS is left as it is.
- **Decision**: earlier records are found by trying the spellings that can be made from the text in use. **Rationale**: a key can't be turned back into a path. **Alternative**: taking over every record found; it would mix logins.
- **Decision**: on macOS the default folder named outright stays its own login. **Rationale**: not known whether Claude Code uses one sign-in for both; kept apart, no hold of one is ended by the other.
