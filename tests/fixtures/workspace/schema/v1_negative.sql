-- MG-319 negative fixtures: each case is applied to a freshly seeded v1 database inside one transaction and must fail
-- with the expected SQLite error text. Format: "-- case: <name> | <expected error substring>".
-- case: orphan revision branch | FOREIGN KEY constraint failed
INSERT INTO revisions VALUES ('rev_0190163d-8694-739b-aea5-966c26f8adaa', 3, 'brn_0190163d-8694-739b-aea5-966c26f8adff',
    '5555555555555555555555555555555555555555555555555555555555555555', '1111111111111111111111111111111111111111111111111111111111111111',
    'none', NULL, '3333333333333333333333333333333333333333333333333333333333333333', '4444444444444444444444444444444444444444444444444444444444444444',
    'user', '', '', '2026-11-30T12:00:00.000Z');
-- case: revision references a missing blob | FOREIGN KEY constraint failed
INSERT INTO revisions VALUES ('rev_0190163d-8694-739b-aea5-966c26f8adab', 3, 'brn_0190163d-8694-739b-aea5-966c26f8ad92',
    'eeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee', '1111111111111111111111111111111111111111111111111111111111111111',
    'none', NULL, '3333333333333333333333333333333333333333333333333333333333333333', '4444444444444444444444444444444444444444444444444444444444444444',
    'user', '', '', '2026-11-30T12:00:00.000Z');
-- case: plan state none with a plan hash | CHECK constraint failed
INSERT INTO revisions VALUES ('rev_0190163d-8694-739b-aea5-966c26f8adac', 3, 'brn_0190163d-8694-739b-aea5-966c26f8ad92',
    '5555555555555555555555555555555555555555555555555555555555555555', '1111111111111111111111111111111111111111111111111111111111111111',
    'none', '2222222222222222222222222222222222222222222222222222222222222222', '3333333333333333333333333333333333333333333333333333333333333333',
    '4444444444444444444444444444444444444444444444444444444444444444', 'user', '', '', '2026-11-30T12:00:00.000Z');
-- case: duplicate revision sequence | UNIQUE constraint failed
INSERT INTO revisions VALUES ('rev_0190163d-8694-739b-aea5-966c26f8adad', 2, 'brn_0190163d-8694-739b-aea5-966c26f8ad92',
    '5555555555555555555555555555555555555555555555555555555555555555', '1111111111111111111111111111111111111111111111111111111111111111',
    'none', NULL, '3333333333333333333333333333333333333333333333333333333333333333', '4444444444444444444444444444444444444444444444444444444444444444',
    'user', '', '', '2026-11-30T12:00:00.000Z');
-- case: task id with candidate prefix | CHECK constraint failed
INSERT INTO tasks VALUES ('cnd_0190163d-8694-739b-aea5-966c26f8adae', 'ses_0190163d-8694-739b-aea5-966c26f8ad95', 'harmony_specialist', '', 'rev_0190163d-8694-739b-aea5-966c26f8ad94', '[]', '[]', 'native', 1, 0, 'queued', '', '2026-11-30T12:00:00.000Z', '2026-11-30T12:00:00.000Z');
-- case: unknown task status | CHECK constraint failed
UPDATE tasks SET status = 'done' WHERE id = 'tsk_0190163d-8694-739b-aea5-966c26f8ad96';
-- case: oversized reason | CHECK constraint failed
UPDATE revisions SET reason = printf('%.2001c', 'x') WHERE sequence = 2;
-- case: blob size mismatch | CHECK constraint failed
INSERT INTO blobs VALUES ('8888888888888888888888888888888888888888888888888888888888888888', 'score', 5, X'7B7D', '2026-11-30T12:00:00.000Z');
-- case: blob hash not lowercase hex | CHECK constraint failed
INSERT INTO blobs VALUES ('888888888888888888888888888888888888888888888888888888888888888G', 'score', 2, X'7B7D', '2026-11-30T12:00:00.000Z');
-- case: unknown blob kind | CHECK constraint failed
INSERT INTO blobs VALUES ('9999999999999999999999999999999999999999999999999999999999999999', 'credentials', 2, X'7B7D', '2026-11-30T12:00:00.000Z');
-- case: strict type violation | cannot store TEXT value in INTEGER column
INSERT INTO view_preferences VALUES ('roll', 'grid', 'x', '2026-11-30T12:00:05.000Z'); UPDATE tasks SET seed = 'seven' WHERE id = 'tsk_0190163d-8694-739b-aea5-966c26f8ad96';
-- case: delete referenced blob | FOREIGN KEY constraint failed
DELETE FROM blobs WHERE hash = '1111111111111111111111111111111111111111111111111111111111111111';
-- case: delete revision with history | FOREIGN KEY constraint failed
DELETE FROM revisions WHERE sequence = 1;
-- case: self parent | CHECK constraint failed
INSERT INTO revision_parents VALUES ('rev_0190163d-8694-739b-aea5-966c26f8ad93', 0, 'rev_0190163d-8694-739b-aea5-966c26f8ad93');
-- case: self dependency | CHECK constraint failed
INSERT INTO task_dependencies VALUES ('tsk_0190163d-8694-739b-aea5-966c26f8ad96', 'tsk_0190163d-8694-739b-aea5-966c26f8ad96');
-- case: unknown usage with token counts | CHECK constraint failed
UPDATE attempts SET input_tokens = 10 WHERE usage_known = 0;
-- case: second workspace row | CHECK constraint failed
INSERT INTO workspace VALUES (2, 'wsp_0190163d-8694-739b-aea5-966c26f8adaf', 1, 'Another', '2026-11-30T12:00:00.000Z', '0.1.0');
-- case: branch head points to a missing revision | FOREIGN KEY constraint failed
UPDATE branches SET head_revision = 'rev_0190163d-8694-739b-aea5-966c26f8adb0' WHERE name = 'main';
