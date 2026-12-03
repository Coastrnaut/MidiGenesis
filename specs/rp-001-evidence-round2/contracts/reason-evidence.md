# Contract: reason evidence record (worker → integration)

A reason is **complete** for this package when all hold:
1. counted links >= 3, or a search trail in `search-log-C##.jsonl` explains fewer;
2. >= 1 counted direct link, or `no_direct_search` lists >= 6 queries over >= 2 sources;
3. every counted link: review verdict supports, identity ok, locator checked, finding accurate, cache_sha256 and
   source_url present, access = full_text;
4. `argument_note` present and names counterevidence or "none found after search";
5. every query and screening decision logged.
The integration step rejects (does not count) any link failing 3; it never edits worker files.
