# Quickstart: MG-3666

1. Synthetic proof: `ctest -C Release -R "^core\.factory_parity$|^cli\.factory_parity_fake200$"`; both pass, the fake
   run reports 0 differences and 0 real calls.
2. Operator proof on the 400 (outside CTest): `midigenesis factory parity --catalogue <funk album> --status
   <funk status.tsv> --profile funk --catalogue <industrial album> --status <industrial status.tsv> --profile
   industrial --overrides <hand-step overrides> --out <run>/parity.json`; read the two total lines; every differ row
   carries its rules and notes.
