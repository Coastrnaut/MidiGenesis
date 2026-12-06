# Contract: campaign guard

CLI: `midigenesis campaign CAMPAIGN.json --dir DIR [--max-jobs N] [--guard on|off]`; `--guard` other values -> exit 2
(`--guard expects on or off`); `--guard` with `--resume` -> exit 2. Summary line gains ` guard=on|off`; job lines gain
` flagged=N`. A guarded job with no passing candidate -> `[campaign.job_failed] ... no candidate passed the guards`, exit 6.
Library: see data-model.md; `campaignGuardVerdict(comp, metrics, ceiling)` is the single check used by both campaigns.
