# Contract: declining recovery (MG-2278)

| Screen | Decline inputs | Must hold |
|--------|----------------|-----------|
| Classic journal offer ("Recover") | No, Escape, close button | recovery.mgj byte-identical; offered again in a new window |
| Song workspace question ("Recover song") | Open read-only, Escape, close button | every workspace file byte-identical; asked again at next open |
| Classic journal offer | Discard + confirm | journal removed (only path). The song workspace question has no Discard |

Test `backlog.r8_005.ac01` = `mg_studio_tests test_recovery_decline_keeps`; its slot `theOracleSeesALostJournal` shows that the check sees a removed journal.
