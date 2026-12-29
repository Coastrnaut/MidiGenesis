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

**6. How an entry knows its own key again.** Decision: an optional field `key_mark` in the entry: a random salt and 128 bits of a SHA-256 of salt
and key. Rationale: two records can use one label for different keys, and nothing else in the record or the store tells them apart. A Claude key
is long and random, so it can't be guessed from the hash; the salt keeps two records from showing that they hold the same key. An older program
refuses such a record and changes nothing, as with the terms field (MG-3528), and a key without terms can't be used for sending anyway.
Alternatives: only say it in the answer (the key would still be lost); a note in the key store beside the key (a second thing to keep in step).

**7. Labels in upper and lower case.** Decision: refuse them on every system. Rationale: Windows documents the name of a stored credential as not
case-sensitive, and a record can move between systems. Alternative: a rule for Windows only; rejected, the same record would mean two things.
