# Data model: MG-3304

- **ContractRow**: code (string), exit (int, one of 2, 3, 4, 7, 8, 9, 10).
- **RunCase**: name, argv, expected exit, expected error code ("" for exit 0), command name (for declared exits).
- **Defect**: text naming the code or run and the two exits.
