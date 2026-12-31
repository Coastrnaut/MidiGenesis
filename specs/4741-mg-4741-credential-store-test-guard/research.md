# Research: MG-4741

## R1 Where does the rule belong?

- **Decision**: inside each platform store, before its system call; and in a wrapper around the command-line key ring's store.
- **Rationale**: every caller (windows, connect dialog, tokens, studio key ring) ends there, and tests also build the Windows
  store directly. A check only in the function that picks the platform store would miss those.
- **Alternatives considered**: a wrapper returned by the picking function (misses direct use and breaks a test that checks the
  returned type); giving every window test a store (about 171 files, and the next new test would forget it).

## R2 What is a test target?

- **Decision**: exactly the prefix `MidiGenesis/test/` plus at least one character, compared byte by byte.
- **Rationale**: read from the tests that reach the real Windows store: `test_credentials`, `test_credentials_multikey`,
  `test_ai_account`, `test_real_validation_connect`, `governance.r6_multikey_redaction`, `qt.r7_credential_store` and the
  `cli` key tests all use it. Only `test_provider_panel` used `MidiGenesis/test-mg172-<random>`. Real names continue after
  `MidiGenesis/` with `claude-api-key` or `compatible-token/`, so none can match.
- **Tests that write to the real Windows store under made-up test names** (reported by another build agent and traced here):
  `cli.r6_studio_keys`, `cli.r6_studio_keys_redaction`, `cli.r6_studio_keys_import`, `backlog.mg_4535.ac02` (all
  `tests/cli/studio/keys/keys_cli_check.cpp`, prefix `MidiGenesis/test/keys-<random>/ring/`) and `test_ai_account`
  (`MidiGenesis/test/mg591-<random>`). The guard allows them, because each name is a test target; it refuses the same calls
  for any other name. A failed check no longer leaves a key behind; a killed run
  can, also in `test_credentials`, `test_credentials_multikey`, `test_provider_panel`, `test_real_validation_connect` and
  `governance.r6_multikey_redaction`. `keys_cli_check.cpp`, `test_credentials.cpp` and `test_credentials_multikey.cpp` also call
  Windows directly, past every store, with test names only; the guard cannot see those calls.
- **Alternatives considered**: also accepting `MidiGenesis/test-` (wider for one test); a list of real names to refuse (a new
  secret would be unprotected until someone adds it).

## R3 How is "0 calls" proved for the Windows store?

- **Decision**: put its three system calls behind a small interface; the store takes the real one by default.
- **Rationale**: the macOS and Linux stores already work so; a stand-in then counts calls, on every platform.
- **Alternatives considered**: running against the real store and checking the key is unchanged (forbidden: it touches the key).

## R4 How is a window "with no store named" proved?

- **Decision**: a factory that a test can set, which the platform-store picker uses when it is set. The test sets a platform store
  with a recording stand-in behind it and then opens a window without naming a store.
- **Rationale**: the window follows its real path, and a broken guard reaches only the stand-in.
- **Consequence**: the setter has no caller in the product; the picker that reads it does. It is named as a test seam.

## R5 Can the key ring's refusal be proved through the real program?

- **Decision**: no. The wrapper is proved with a counting stand-in, and a check reads the host's source to see that each real
  store is created inside the wrapper.
- **Rationale**: starting the real program without a test prefix would reach the real key ring if the guard were broken.
- **Alternatives considered**: a new variable that swaps the store in the shipped program (adds a way to redirect real keys).

## R6 Other stored secrets

- Server tokens (`MidiGenesis/compatible-token/...`) and the studio key ring use the platform store: covered.
- Transcripts and session audits use Windows data protection on their own files: no named secret is read or changed.
- The development key variable is off by default and is not a stored secret. The key file is an ordinary file.
