# Quickstart: MG-1506

Deferred to the final test run.

1. `ctest --preset agent-ninja-release -R "^evidence\.r8_kit_rec_(verify|bundle_parts|sha256sums|sealed_names)$"`: passes.
2. `mg_evidence kit verify --bundle <a copied bundle folder>`: exit 0 with the number of parts and files.
3. Change one byte of a part in the copy: exit 5, the part is named. Delete the copy.
