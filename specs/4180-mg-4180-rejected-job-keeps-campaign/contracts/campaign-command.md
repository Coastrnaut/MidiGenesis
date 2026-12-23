# Contract: `midigenesis campaign` (MG-4180)

- Progress (stdout, as the job ends): `job <id> rejected <k>/<N> flagged=<n> codes=<code>[,<code>...]` instead of the
  `job <id> done ...` line.
- For each rejected job, after the summary line: `campaign: job '<id>' rejected: <code>[, <code>...]` (stderr).
- The summary line gains ` rejected=<N>` before ` guard=` only when N > 0.
- Exit: 0 when no job is rejected; 6 when any job of the campaign is rejected (also on a resume that runs nothing);
  3 for a write fault; 6 with `[campaign.job_failed]` when a job produced no candidate (unchanged).
- campaign_report.json: `jobsRejected` and `rejected: [{"id", "codes"}]` only when N > 0.
