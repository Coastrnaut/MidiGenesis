#!/usr/bin/env python3
"""MG-585 online-offer docs check (standard library only).

The owner amendment 2026-12-01 replaced "offline is default" with: the studio offers AI generation first, opens no
outbound connection before the person accepts, records cloud consent, always announces the offline fallback, never
switches providers automatically and never resends uncertain requests. This checker requires those statements in the
constitution and the privacy, provider operations and AI composer guides, requires the constitution version 2.2.0 with
its amendment note, and refuses any remaining "offline is/by default" claim in those files.

Usage: python -I scripts/online_offer_docs_check.py   -> prints "online offer docs: OK (...)" and exits 0.
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
COMMON = "offers AI generation first"
REQUIRED = {
    ".specify/memory/constitution.md": [
        COMMON, "before the person accepts", "cloud consent", "always announced",
        "no automatic switch", "uncertain requests", "**Version**: 2.2.0", "Amendment 2.2.0 (2026-12-01)",
    ],
    "docs/guides/privacy-security.md": [
        COMMON, "before you accept", "always announced", "offline_probe.py pre-acceptance",
        "ai/onlineOffer/choice",
    ],
    "docs/guides/provider-operations.md": [
        COMMON, "before the person accepts", "always announced", "switch_refused", "mg::ai::OnlineOfferPolicy",
    ],
    "docs/guides/ai-composer.md": [
        COMMON, "always announced", "no automatic switch",
    ],
    "docs/lab/engineering/release/offline-regression.md": [
        "offline_probe.py pre-acceptance", "release.offline_pre_acceptance",
    ],
}
FORBIDDEN = re.compile(r"offline\s+(is|by)\s+(the\s+)?default|offline[- ]only\s+by\s+default", re.IGNORECASE)


def main() -> int:
    problems: list[str] = []
    for rel, phrases in REQUIRED.items():
        path = ROOT / rel
        if not path.is_file():
            problems.append(f"{rel}: missing file")
            continue
        text = path.read_text(encoding="utf-8")
        flat = " ".join(text.split())  # statements may wrap across lines
        for p in phrases:
            if " ".join(p.split()) not in flat:
                problems.append(f"{rel}: missing statement '{p}'")
        for m in FORBIDDEN.finditer(flat):
            problems.append(f"{rel}: outdated claim '{m.group(0)}'")
    for p in problems:
        print("FAIL:", p)
    if problems:
        print(f"online offer docs: FAILED ({len(problems)} problems)")
        return 1
    print(f"online offer docs: OK ({len(REQUIRED)} files, {sum(map(len, REQUIRED.values()))} statements, 0 outdated claims)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
