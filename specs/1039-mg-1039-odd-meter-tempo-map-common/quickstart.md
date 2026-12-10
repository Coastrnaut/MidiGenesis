# Quickstart: MG-1039
1. Build `mg_core_tests` and `mg_oracle_smf` through the build token.
2. `ctest -R "^(export\.smf_pack_timebase|export\.smf_contract|oracle\..*)$"` through the test token.
3. Targeted: production tests (`-R "production"`), `^(governance|docs)\.`.
