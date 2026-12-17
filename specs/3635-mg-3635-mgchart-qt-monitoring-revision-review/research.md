# Research: MG-3635

- **Decision**: worker-thread reads (QtConcurrent + QFutureWatcher) with a generation counter per read kind; an answer
  whose generation is older than the latest request is dropped. **Rationale**: long or hung folder reads never block
  the UI and never overwrite newer data. **Alternatives**: a timer-polled synchronous read (blocks); cancelling futures
  (QtConcurrent::run cannot be cancelled).
- **Decision**: on a failed list read keep the last rows, mark them "(stale)", read "Disconnected", disable controls;
  the next successful read reconnects. **Rationale**: honest status without losing context.
- **Decision**: the read model is Qt-free in src/workspace and shared with the CLI. **Rationale**: one answer for
  status and cancel on every surface; core stays Qt-free.
- **Decision**: rollback is generation-checked, writes a journal line first, then replaces the pointer atomically, and
  only to a verified prior revision. **Rationale**: no lost updates and a durable trail. **Open**: moving it onto the
  MG-3632 revision store (title lease, its journal), which landed after this reader was written.
- **Decision (gap)**: a controller workspace gets a derived run id, the first 32 hex characters of SHA-256 of its folder
  name. **Rationale**: the queue, details and cancel all key on a 32-hex id; `run.json`'s own `run_id`
  (`run-<16 hex>-<8 hex>`) is absent before the first run and has another shape. **Alternatives**: plan digest prefix
  (two workspaces of one plan would collide).
