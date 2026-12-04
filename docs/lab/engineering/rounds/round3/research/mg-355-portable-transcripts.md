# MG-355 Portable transcripts: research notes and deferred design

One new source (S774) and one registered source (S454) inform MG-355.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S454 | Microsoft Learn, CryptProtectData | Remarks | Usually only the same user on the same computer can decrypt (roaming profiles excepted); a MAC detects tampering. | Account-bound ciphertext is useless elsewhere, so a song must never depend on it and archives exclude it by default. | DPAPI with CRYPTPROTECT_LOCAL_MACHINE (still machine-bound). | `test_workspace_portable_transcripts` |
| S774 | NIST SP 800-132 (2010), Password-Based Key Derivation, Part 1: Storage Applications | Abstract | Master keys derived from passwords or passphrases protect stored data or the keys protecting it. | A future portable scheme would derive a key from a passphrase the musician holds; it needs approval and key-handling design first. | Shipping a key inside the archive (no protection). | none (deferred design) |

## What ships (MG-355)

- Default `excluded`: archives carry no transcript rows, settings, ciphertext or plaintext.
- Explicit `protected` (API only): rows and settings kept exactly as stored; readable only where the original Windows
  account's protection is available; the song opens without them.
- No readable policy: export takes no cipher and never decrypts.

## Deferred: portable transcript encryption (needs owner approval)

Not implemented. A future design must meet all of the following before it can be proposed for approval:

1. Explicit opt-in per export, with a plain statement that a passphrase protects the transcripts and cannot be
   recovered by MidiGenesis.
2. Key derivation from a passphrase with a random salt and a work factor chosen from current guidance (S774 family or a
   memory-hard successor), parameters recorded in the archive manifest.
3. Authenticated encryption of each transcript (or of a transcript bundle) so tampering is detected; no unauthenticated
   mode, no silent fallback to plaintext or to account-bound ciphertext.
4. Passphrases and derived keys never stored in the workspace, archives, logs or settings; entered per operation.
5. Import keeps transcripts encrypted until the musician opens one and supplies the passphrase; the song never needs it.
6. Tests with fixed test vectors, wrong-passphrase refusal and tamper detection; no claim of security review without one.

Limitations: the tests use a test-only keyed transform in place of DPAPI; real DPAPI ciphertext was not moved to a second
machine or account (optional real validation). S774 was read at abstract level.
