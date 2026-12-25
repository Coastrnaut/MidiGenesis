# Research: A stored Claude key is never lost silently

**1. How to know that a label is in use.** Decision: a new question with three answers (yes, no, cannot say). Rationale: `has` and `read` answer
"no" for a locked store and for a damaged value; a caller that trusts them replaces the key. Windows tells ERROR_NOT_FOUND apart, the Keychain
errSecItemNotFound, the Secret Service NotFound. Alternative: use `has`; rejected for that reason.

**2. How to make "ask, then store" one step.** Decision: a named lock for all programs of the person. Rationale: CredWriteW always replaces;
there is no create-only call. The record's lock is not enough, because two records share one store. Alternative: only ask; rejected, two programs
could both hear "no".

**3. What the undo may delete.** Decision: compare the stored key with the one this call stored. Rationale: it also covers a key that another
program stored since. Alternative: remember and put back the earlier value (as `claude_connect_service.cpp` does); not needed when nothing is
ever replaced.

**4. A deletion that fails after the record was saved.** Decision (MG-4756): put the record back. Rationale: the person repeats one command, and no key is
stored without an entry. Alternative: a "deletion owed" mark in the record; rejected, older versions refuse a record with an unknown field.

**5. Repeating `remove` on a removed entry.** Decision: refuse as today, show a notice in the list. Rationale: the key under that label can belong
to another record; deleting it would be the fault this feature fixes.
