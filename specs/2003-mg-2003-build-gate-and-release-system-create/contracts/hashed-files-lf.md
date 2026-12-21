# Contract: governance.hashed_files_lf

- Each file that differs: `hashed files: <path>: a Windows checkout changes the bytes (stored <blob>, checked out <blob>)`.
- Each recorded hash that differs: `hashed files: <path>: SHA-256 <found>, recorded <recorded>`.
- An empty scope is a failure, not a pass.
- Success: `hashed files: OK (<n> files, <m> recorded hashes, planted repository refused)`.
- The script writes only below its work folder.
