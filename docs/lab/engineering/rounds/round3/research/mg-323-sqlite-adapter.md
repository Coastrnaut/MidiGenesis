# MG-323 SQLite adapter: research notes

Round 3 research note (one file per feature). Sources S470, S471, S472 and S478 are registered in
docs/lab/engineering/research/sources.json and docs/lab/engineering/research/source-register.md. Each was read live on 2026-11-30 as a read-only page
fetch. ADR R3-0001 sources S360-S362, S376 and S377 also apply. Claims are paraphrased. Nothing was downloaded or
committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S470 | Qt 6, QSqlDatabase class | Detailed Description; addDatabase/removeDatabase warnings; setConnectOptions | A connection may be used only by the thread that created it. Connections are identified by name. Options apply only before open(). | Each store gets a unique connection name and checks the calling thread on every call. Another thread gets `ws.store.thread`. | One shared connection behind a mutex (rejected: Qt forbids cross-thread use). | `test_workspace_sqlite` oneTransactionPerStoreAndThreadAffinity |
| S471 | Qt 6, SQL Database Drivers, QSQLITE section | Connection options | QSQLITE_BUSY_TIMEOUT, QSQLITE_OPEN_READONLY and QSQLITE_OPEN_NOFOLLOW exist. Qt bundles SQLite 3. | Set an explicit busy timeout, refuse symbolic links, and use a real read-only open for second viewers. | Rely on driver defaults (rejected: the page states no default timeout). | busyWriterAndRollback, readOnlyStoreNeverWrites (file hash unchanged) |
| S472 | Qt 6, QSqlQuery class | Approaches to Binding Values; prepare(); exec(QString) | Values bind to ? placeholders. For SQLite, exec(QString) runs one statement. | All value-carrying SQL goes through one prepared-statement helper. Migration DDL is split into single statements. | String-built SQL (rejected). | hostileTextRoundTrips; `governance.workspace_access_negative_sql` |
| S478 | Python 3, sqlite3 module | connect(uri=True), mode=ro; sqlite_version | Python can open a database read-only through a file: URI. Its SQLite build is independent of Qt's. | An independent oracle verifies the adapter's output without project code. | Self-verification through the adapter only (rejected: not independent). | `governance.workspace_sqlite_oracle` |

Observed on this host (test output, 2026-11-30): effective engine through Qt 6.11.1 QSQLITE = SQLite 3.53.0; Python
oracle engine = 3.49.1. Not measured: process-kill, I/O-fault and power-cut behaviour (later recovery features).
Disk-full and permission errors are mapped from SQLite result codes. They were not reproduced on a real full disk.
