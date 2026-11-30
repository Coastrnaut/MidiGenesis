# Data model: MG-315 Evaluation protocol

Markdown structures parsed by `scripts/evaluation_protocol_check.py`.

## Walkthrough script (protocol `### W<n> - <title>` subsection)
Required labelled lines: `**Journey:**`, `**Preconditions:**`, `**Steps:**` (numbered list follows),
`**Success criteria:**`, `**Features:**` (MG-IDs), `**Evidence class:** owner-walkthrough`, `**Status:** pending`.

## Record form (protocol `## Record form` table; one record file per performed walkthrough)
Fields: `Walkthrough`, `Status` (`pending` | `performed` | `not performed`), `Performer role` (`owner` | `P<n>`),
`Date` (YYYY-MM-DD), `Source revision` (7-40 hex), `Build`, `Evidence class`, `Consent record`, `Observations`,
`Issues`, `Owner decisions`.
Rules: `performed` requires Date, Source revision, Performer role. Performer `P<n>` or evidence class
`participant-session` requires `Consent record` = `C<n>`. No e-mail or user-profile path anywhere.

## Evidence class
`automated` | `scripted-measurement` | `owner-walkthrough` | `participant-session` (optional).

## Owner decision (protocol `## Owner decisions` table)
Columns: ID (`OD-E<n>`), Decision, Source/date, Effect.

## States
Record: pending -> performed | not performed (reason). No transition back to pending once performed (new record instead).
