# Data model: MG-4755

- **Output name**: the option (`--out`) and the path the person gave. Empty when the option is absent; then it is not compared.
- **Input name**: what the person calls it (`the plan`, `the --base file`) and its path.
- **Clash**: an output that is an input, or two outputs that are one file. The first clash found is reported.
