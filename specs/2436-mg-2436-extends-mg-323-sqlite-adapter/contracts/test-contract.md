# Contract: backlog.r8_163.ac01_unicode_title_after_migration

- Passes when, for both titles, the title bytes, head and version hashes are equal after the upgrade and after one more reopen, the schema is current and the integrity check is empty, AND the planted lossy copy is reported as different.
- Prints "sqlite_unicode_migration_check: OK" only then.
