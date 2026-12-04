# Contract: rp170_golden_churn.py output

CLI: `python -I docs/lab/eng-support/tools/rp170_golden_churn.py [--ref origin/main] [--limit 2000] [--out PATH]`
Pin `--ref` to a commit id for reproducible numbers (origin/main moves).

JSON object, keys sorted, no run timestamps (`_r35` = Rounds 3-5 subset):
- `window`: {ref, head, commits, nonmerge_commits, first_date, last_date, r35_first_sha, r35_first_date, r35_nonmerge_commits, r35_merges}
- `events`: {all, r35, co_changed_r35, separate_r35}
- `fixture_renames_excluded`: int
- `class_totals_r35`: {class: events}
- `repin_commits`: {all, r35}
- `separate_repin_commits`: {all, r35, shas_r35[]}
- `message_repin_commits`: {all, r35, shas_r35[]}
- `lines_per_repin_r35`: {median, p90, total, per_commit_median}
- `triggers_r35`: {subsystem: events}
- `branches_r35`: {merged, with_separate_repin, with_any_repin, fraction_separate, fraction_any}
- `post_failed_gate_r35`: {count, shas[]}
- `lead_fix_on_main_r35`: {count, shas[]}
- `hash_pin_test_diffs`: {all, strict, pinned_lines}
- `per_file`: [{path, class, repins, repins_r35, separate_r35, lines_total_r35, lines_median_r35}] sorted by (-repins_r35, -repins, path)
- `separate_commit_details_r35`: [{sha, subject, trigger_sha, files[]}]
Exit 0 on success; 2 if git fails.
