# MG-316 Research review gate: Round 3 evidence register and decision map

Round 3 research note. Access date for every source: 2026-11-30. Validate with
`mg_repo_check research-review` (CTest `research.review_gate`, negative suite
`research.review_gate_negative`). Register: `docs/lab/engineering/research/sources.json` and `docs/lab/engineering/research/source-register.md`.

## Scope and method

Scope: every Round 3 source (IDs S300 and above) in the register, the 13 evidence rows of the AutoCreator section-3
table, and the design decisions of AutoCreator sections 3-6. For each decision the map below names the sources that
support it, a falsifiable test hypothesis and the owning Round 3 features.

Method: (1) inventory of the register after merging the MG-302..MG-313, MG-317..MG-321 and MG-482..MG-484 research;
(2) URL-by-URL match of the section-3 table against the register; (3) read-only page fetches on 2026-11-30 for the
missing plan sources and for decisions in sections 4-6 that had no source (S450-S465; S455 and S462 were withdrawn after merging because MG-495 had registered the same pages as S414 and S419); (4) a critical re-read of the
other agents' entries (claims, verification levels, samples, duplicates) recorded under "Independent review findings";
(5) an offline checker that enforces the thresholds and the traceability rules.

Thresholds: at least 40 verified Round 3 sources (verification level other than "bibliographic record"), counted also
as distinct URLs so duplicate registrations do not inflate the count; at least five primary music co-creation
studies; all 13 section-3 rows present. Result at the time of writing: 101 Round 3 sources, 101 verified, 96 distinct
URLs; 9 primary co-creation studies; 13/13 plan rows present.

Non-goals: this is not a systematic full-text literature review; it contains no legal opinion and no statement that
any asset, dependency or output is free of third-party rights; it reports no human-participant, listening, DAW or
hardware result. No statement in this note is observed MidiGenesis user evidence.

## Source inventory

Every Round 3 register entry with its verification level, access date and the features it informs. URL, exact
section (locator), paraphrased claim and limitations of each entry are in the register; the checker requires all of
them to be non-empty.

| ID | Title | Verification | Accessed | Informs |
|---|---|---|---|---|
| S300 | QWidget Class (Qt 6 documentation): grab() and accessibleName | official page | 2026-11-30 | MG-302, MG-520 |
| S301 | QGuiApplication Class (Qt 6 documentation): supported command line ... | official page | 2026-11-30 | MG-302 |
| S302 | QKeySequence Class (Qt 6 documentation): SequenceFormat and standar... | official page | 2026-11-30 | MG-302 |
| S303 | Task Analysis: Support Users in Achieving Their Goals | official page | 2026-11-30 | MG-303 |
| S310 | Guidelines for Human-AI Interaction | full text | 2026-11-30 | MG-304, MG-310, MG-313 |
| S311 | HAX Toolkit Design Library: Guidelines for Human-AI Interaction (G1... | official page | 2026-11-30 | MG-304 |
| S312 | HAX Toolkit: Guidelines for Human-AI Interaction overview and toolk... | official page | 2026-11-30 | MG-304 |
| S313 | 10 Usability Heuristics for User Interface Design | official page | 2026-11-30 | MG-305 |
| S314 | 10 Usability Heuristics Applied to Complex Applications | official page | 2026-11-30 | MG-305 |
| S315 | 8 Design Guidelines for Complex Applications | official page | 2026-11-30 | MG-305 |
| S316 | Severity Ratings for Usability Problems | official page | 2026-11-30 | MG-305 |
| S317 | How to Conduct a Heuristic Evaluation | official page | 2026-11-30 | MG-305 |
| S320 | Live 12 Reference Manual, chapter 10 Editing MIDI (10.8 Multi-Clip ... | official page | 2026-11-30 | MG-306 |
| S321 | Cubase Pro 16 Operation Manual: Handling Several MIDI Parts (Multip... | official page | 2026-11-30 | MG-306 |
| S322 | Logic Pro User Guide for Mac: Use project alternatives and backups | official page | 2026-11-30 | MG-306 |
| S323 | Bitwig Studio User Guide, chapter 11 Working with Note Events: Laye... | official page | 2026-11-30 | MG-306 |
| S324 | Bitwig Studio 6.0 Release Notes (Detail Editor layered editing and ... | official page | 2026-11-30 | MG-306 |
| S325 | FL Studio Online Manual: Piano roll (ghost notes, ghost channels, e... | official page | 2026-11-30 | MG-306 |
| S326 | AI Song Contest: Human-AI Co-Creation in Songwriting | full text | 2026-11-30 | MG-307 |
| S327 | Novice-AI Music Co-Creation via AI-Steering Tools for Deep Generati... | abstract | 2026-11-30 | MG-307, MG-310, MG-313 |
| S328 | AI as Social Glue: Uncovering the Roles of Deep Generative AI durin... | abstract | 2026-11-30 | MG-307 |
| S329 | Music Creation by Example | abstract | 2026-11-30 | MG-307 |
| S330 | Human-AI Music Creation: Understanding the Perceptions and Experien... | abstract | 2026-11-30 | MG-307 |
| S331 | Evaluating Human-AI Interaction via Usability, User Experience and ... | full text | 2026-11-30 | MG-307 |
| S332 | Expressive Communication: Evaluating Developments in Generative Mod... | full text | 2026-11-30 | MG-307 |
| S335 | Web Content Accessibility Guidelines (WCAG) 2.2, W3C Recommendation... | full text | 2026-11-30 | MG-308 |
| S336 | Guidance on Applying WCAG 2 to Non-Web Information and Communicatio... | official page | 2026-11-30 | MG-308 |
| S337 | Qt 6 documentation: Accessibility for QWidget Applications | official page | 2026-11-30 | MG-308 |
| S338 | Qt 6 documentation: Accessibility (overview) | official page | 2026-11-30 | MG-308 |
| S339 | Qt 6 documentation: QStyleHints (colorScheme, accessibility) and QA... | official page | 2026-11-30 | MG-308 |
| S340 | UI Automation Overview (Win32) | official page | 2026-11-30 | MG-308 |
| S341 | Complete guide to Narrator: Appendix B Narrator keyboard commands a... | official page | 2026-11-30 | MG-308 |
| S342 | High contrast parameter (SPI_GETHIGHCONTRAST) | official page | 2026-11-30 | MG-308 |
| S343 | Contrast themes (Windows apps design guidance) | official page | 2026-11-30 | MG-308 |
| S344 | Accessibility Insights for Windows: overview (Live Inspect, FastPas... | official page | 2026-11-30 | MG-308 |
| S360 | Write-Ahead Logging | official page | 2026-11-30 | MG-317, MG-319 |
| S361 | Pragma statements supported by SQLite | official page | 2026-11-30 | MG-317, MG-319 |
| S362 | SQLite Foreign Key Support | official page | 2026-11-30 | MG-317, MG-319 |
| S363 | SQLite Online Backup API | official page | 2026-11-30 | MG-317 |
| S364 | SQLite Copyright | official page | 2026-11-30 | MG-317 |
| S365 | SQL Database Drivers (QSQLITE) | official page | 2026-11-30 | MG-317 |
| S366 | Thread-Support in Qt Modules | official page | 2026-11-30 | MG-317 |
| S367 | RFC 9562: Universally Unique IDentifiers (UUIDs) | official page | 2026-11-30 | MG-318 |
| S368 | How To Corrupt An SQLite Database File | official page | 2026-11-30 | MG-317 |
| S369 | Limits In SQLite | official page | 2026-11-30 | MG-319, MG-321 |
| S370 | RFC 8785: JSON Canonicalization Scheme (JCS) | official page | 2026-11-30 | MG-320 |
| S371 | FIPS 180-4 Secure Hash Standard (SHS) | official page | 2026-11-30 | MG-320, MG-321 |
| S372 | Pro Git, 10.2 Git Internals - Git Objects | official page | 2026-11-30 | MG-321 |
| S373 | Git hash function transition | official page | 2026-11-30 | MG-321 |
| S374 | SQLite Over a Network, Caveats and Considerations | official page | 2026-11-30 | MG-317 |
| S375 | SQLite As An Application File Format | official page | 2026-11-30 | MG-317 |
| S376 | BEGIN TRANSACTION | official page | 2026-11-30 | MG-317 |
| S377 | STRICT Tables | official page | 2026-11-30 | MG-319 |
| S380 | 10 Usability Heuristics for User Interface Design | official page | 2026-11-30 | MG-309, MG-310, MG-313 |
| S381 | Progressive Disclosure | official page | 2026-11-30 | MG-309 |
| S382 | Ableton Live 12 Reference Manual: Live Concepts | official page | 2026-11-30 | MG-309, MG-311 |
| S383 | QMainWindow Class (saveState/restoreState, dock widgets) | official page | 2026-11-30 | MG-309 |
| S384 | Mental Models and User Experience Design | official page | 2026-11-30 | MG-310 |
| S387 | Scalable Vector Graphics (SVG) 2: Document Structure | official page | 2026-11-30 | MG-311 |
| S388 | Web Content Accessibility Guidelines (WCAG) 2.2 | official page | 2026-11-30 | MG-311, MG-312 |
| S389 | Understanding Success Criterion 1.4.11: Non-text Contrast | official page | 2026-11-30 | MG-312 |
| S390 | Color Universal Design (CUD): How to make figures and presentations... | official page | 2026-11-30 | MG-312 |
| S391 | A Physiologically-based Model for Simulation of Color Vision Defici... | official page | 2026-11-30 | MG-312 |
| S392 | QPalette Class | official page | 2026-11-30 | MG-312 |
| S393 | QStyleHints Class (colorScheme, accessibility) | official page | 2026-11-30 | MG-312 |
| S394 | Typography in Windows | official page | 2026-11-30 | MG-312 |
| S395 | Contrast themes (Windows apps) | official page | 2026-11-30 | MG-312 |
| S396 | Error-Message Guidelines | official page | 2026-11-30 | MG-313 |
| S397 | Error Messages (Windows desktop UX guidelines) | official page | 2026-11-30 | MG-313 |
| S398 | Visibility of System Status (Usability Heuristic #1) | official page | 2026-11-30 | MG-313 |
| S400 | Claude API errors (HTTP errors, Retries) | official page | 2026-11-30 | MG-482, MG-484 |
| S401 | Server Side Request Forgery Prevention Cheat Sheet | official page | 2026-11-30 | MG-482 |
| S402 | QNetworkAccessManager Class (Qt 6) | official page | 2026-11-30 | MG-482 |
| S403 | Models overview (Claude API model IDs and the Models API) | official page | 2026-11-30 | MG-482, MG-483 |
| S404 | RFC 6454: The Web Origin Concept | full text | 2026-11-30 | MG-483 |
| S405 | Secrets Management Cheat Sheet | official page | 2026-11-30 | MG-483 |
| S406 | Choosing the right model | official page | 2026-11-30 | MG-484 |
| S410 | Web Content Accessibility Guidelines (WCAG) 2.2 | official page | 2026-11-30 | MG-315 |
| S411 | Complete guide to Narrator | official page | 2026-11-30 | MG-315 |
| S412 | Accessibility Insights for Windows: overview (Live Inspect, FastPas... | official page | 2026-11-30 | MG-315 |
| S413 | Thinking Aloud: The #1 Usability Tool | official page | 2026-11-30 | MG-315 |
| S414 | API and data retention (Claude Platform documentation) | official page | 2026-11-30 | MG-495 |
| S415 | How long do you store my organization's data? (commercial data rete... | official page | 2026-11-30 | MG-495 |
| S416 | Commercial Terms of Service | official page | 2026-11-30 | MG-495 |
| S417 | LM Studio: Offline Operation | official page | 2026-11-30 | MG-495 |
| S418 | LM Studio: Serve on Local Network | official page | 2026-11-30 | MG-495 |
| S419 | LM Studio: Server Settings | official page | 2026-11-30 | MG-495 |
| S420 | QPainter Class (Qt 6) | official page | 2026-11-30 | MG-407, MG-408 |
| S421 | QOpenGLWidget Class (Qt 6) | official page | 2026-11-30 | MG-407 |
| S422 | 2D Painting Example (Qt OpenGL) | official page | 2026-11-30 | MG-407 |
| S423 | Graphics View Framework (Qt 6) | official page | 2026-11-30 | MG-407 |
| S424 | Coordinate System (Qt 6) | official page | 2026-11-30 | MG-407, MG-408 |
| S425 | What Every Computer Scientist Should Know About Floating-Point Ar... | full text | 2026-11-30 | MG-408 |
| S426 | Live 12 Reference Manual: Editing MIDI, section 10.8 Multi-Clip E... | official page | 2026-11-30 | MG-409 |
| S427 | Understanding Success Criterion 1.4.1: Use of Color (WCAG 2.2) | official page | 2026-11-30 | MG-410 |
| S428 | High DPI (Qt 6) | official page | 2026-11-30 | MG-408 |
| S429 | QRhiWidget Class (Qt 6.8) | official page | 2026-11-30 | MG-407 |
| S430 | The Keystroke-Level Model for User Performance Time with Interact... | abstract | 2026-11-30 | MG-314 |
| S431 | Using the Keystroke-Level Model to Estimate Execution Times | full text | 2026-11-30 | MG-314 |
| S432 | QTest Namespace (Qt Test) | official page | 2026-11-30 | MG-314 |
| S433 | QElapsedTimer Class | official page | 2026-11-30 | MG-314 |
| S434 | Quantitative vs. Qualitative Usability Testing | official page | 2026-11-30 | MG-314 |
| S435 | How should we obtain, record and manage consent? | official page | 2026-11-30 | MG-486 |
| S436 | Secure Hash Standard (SHS), FIPS PUB 180-4 | official page | 2026-11-30 | MG-487 |
| S437 | LLM02:2025 Sensitive Information Disclosure | official page | 2026-11-30 | MG-487, MG-488 |
| S438 | Principle (c): Data minimisation | official page | 2026-11-30 | MG-488 |
| S439 | LLM01:2025 Prompt Injection | official page | 2026-11-30 | MG-489 |
| S440 | LLM05:2025 Improper Output Handling | official page | 2026-11-30 | MG-489 |
| S441 | Mitigate jailbreaks and prompt injections | official page | 2026-11-30 | MG-488, MG-489 |
| S442 | Define tools | official page | 2026-11-30 | MG-489 |
| S443 | The JavaScript Object Notation (JSON) Data Interchange Format (R... | full text | 2026-11-30 | MG-489 |
| S444 | JSON Schema Validation: A Vocabulary for Structural Validation o... | full text | 2026-11-30 | MG-489 |
| S450 | QPainter Class (Qt 6 documentation): Performance and paint devices | official page | 2026-11-30 | MG-316 |
| S451 | QOpenGLWidget Class (Qt 6 documentation) | official page | 2026-11-30 | MG-316 |
| S452 | 2D Painting Example (Qt OpenGL, Qt 6 documentation) | official page | 2026-11-30 | MG-316 |
| S453 | QRhiWidget Class (Qt 6.8 documentation) | official page | 2026-11-30 | MG-316 |
| S454 | CryptProtectData function (dpapi.h) | official page | 2026-11-30 | MG-316 |
| S456 | AI-Assisted Music Production: A User Study on Text-to-Music Models | full text | 2026-11-30 | MG-316 |
| S457 | Supporting Creative Ownership through Deep Learning-Based Music Var... | full text | 2026-11-30 | MG-316 |
| S458 | CredWriteW function (wincred.h) | official page | 2026-11-30 | MG-316 |
| S459 | Atomic Commit In SQLite | official page | 2026-11-30 | MG-316 |
| S460 | Model Context Protocol specification 2025-06-18: Transports | official page | 2026-11-30 | MG-316 |
| S461 | LM Studio: OpenAI Compatibility Endpoints | official page | 2026-11-30 | MG-316 |
| S463 | Response Times: The 3 Important Limits | official page | 2026-11-30 | MG-316 |
| S464 | Handling stop reasons (Claude API documentation) | official page | 2026-11-30 | MG-316 |
| S465 | Qt for Windows - Graphics Acceleration | official page | 2026-11-30 | MG-316 |
| S470 | QSqlDatabase Class (Qt 6) | official page | 2026-11-30 | MG-323, MG-324 |
| S471 | SQL Database Drivers (Qt 6), section QSQLITE for SQLite (Version ... | official page | 2026-11-30 | MG-323, MG-325 |
| S472 | QSqlQuery Class (Qt 6) | official page | 2026-11-30 | MG-323 |
| S473 | Isolation In SQLite | official page | 2026-11-30 | MG-322, MG-324, MG-326 |
| S474 | LockFileEx function (fileapi.h) | official page | 2026-11-30 | MG-325 |
| S475 | CreateFileW function (fileapi.h) | official page | 2026-11-30 | MG-325 |
| S476 | QLockFile Class (Qt 6) | official page | 2026-11-30 | MG-325 |
| S477 | std::atomic<std::shared_ptr> (C++20) | official page | 2026-11-30 | MG-326 |
| S478 | sqlite3 - DB-API 2.0 interface for SQLite databases (Python 3) | official page | 2026-11-30 | MG-323 |
| S480 | QAudioSink Class (Qt Multimedia 6) | official page | 2026-11-30 | MG-512, MG-517, MG-519 |
| S481 | Live 12 Reference Manual, chapter 6 Arrangement View (6.3 Transpo... | official page | 2026-11-30 | MG-512, MG-513 |
| S482 | FluidSynth API reference: MIDI Channel Messages | official page | 2026-11-30 | MG-514, MG-515 |
| S483 | FluidSynth API reference: SoundFont Management | official page | 2026-11-30 | MG-514 |
| S484 | General MIDI Level 1 | official page | 2026-11-30 | MG-515 |
| S485 | Live 12 Reference Manual, chapter 18 Mixing (18.1 The Live Mixer,... | official page | 2026-11-30 | MG-516 |
| S490 | Access keys design guidelines (Windows apps) | official page | 2026-11-30 | MG-527 |
| S491 | Keyboard accelerators (Windows apps) | official page | 2026-11-30 | MG-527, MG-528 |
| S492 | QShortcut Class (Qt 6) | official page | 2026-11-30 | MG-527 |
| S493 | QKeySequence Class (Qt 6) | official page | 2026-11-30 | MG-527 |
| S494 | Keyboard Focus in Widgets (Qt 6) | official page | 2026-11-30 | MG-528 |
| S495 | Keyboard accessibility (Windows apps) | official page | 2026-11-30 | MG-528 |
| S496 | Expose basic accessibility information (Windows apps) | official page | 2026-11-30 | MG-529 |
| S497 | QWidget Class: accessibleName and accessibleDescription (Qt 6) | official page | 2026-11-30 | MG-529 |
| S500 | FL Studio Online Manual: Piano roll (Ghost Notes, Ghost Note Menu... | official page | 2026-11-30 | MG-412, MG-413 |
| S501 | Logic Pro User Guide: View multiple MIDI regions in the Piano Rol... | official page | 2026-11-30 | MG-411, MG-414 |
| S502 | QUndoCommand Class (Qt 6): command compression (id, mergeWith) an... | official page | 2026-11-30 | MG-413, MG-414 |
| S503 | WAI-ARIA Authoring Practices Guide: Listbox Pattern (Keyboard Int... | official page | 2026-11-30 | MG-415 |
| S504 | Modes in User Interfaces: When They Help and When They Hurt Users | official page | 2026-11-30 | MG-413, MG-414 |
| S505 | Preventing User Errors: Avoiding Conscious Mistakes | official page | 2026-11-30 | MG-414, MG-415 |
| S510 | Live 12 Reference Manual: Arrangement View (6.1 Layout, 6.2 Navig... | official page | 2026-11-30 | MG-432, MG-433, MG-434, MG-435, MG-436 |
| S511 | A review of overview+detail, zooming, and focus+context interfaces | bibliographic record | 2026-11-30 | MG-432, MG-436 |
| S512 | The eyes have it: a task by data type taxonomy for information vi... | bibliographic record | 2026-11-30 | MG-436 |
| S513 | Understanding Success Criterion 2.5.7: Dragging Movements (WCAG 2.2) | official page | 2026-11-30 | MG-433, MG-435 |
| S514 | QAbstractScrollArea Class (Qt Widgets) | official page | 2026-11-30 | MG-436 |
| S520 | Optimistic Offline Lock (Patterns of Enterprise Application Archi... | official page | 2026-11-30 | MG-327 |
| S521 | QUndoStack Class (Qt 6) | official page | 2026-11-30 | MG-327 |
| S522 | Language Server Protocol Specification 3.17, Text Document Synchr... | official page | 2026-11-30 | MG-328 |
| S523 | RFC 9110 HTTP Semantics, section 13.1.1 If-Match | full text | 2026-11-30 | MG-327, MG-329 |
| S524 | Model/View Programming (Qt 6) | official page | 2026-11-30 | MG-330 |
| S525 | Model Context Protocol specification 2026-07-28: Server Tools | official page | 2026-11-30 | MG-331 |
| S530 | Partial Indexes | official page | 2026-11-30 | MG-485 |
| S531 | Rate limits (Claude Platform documentation) | official page | 2026-11-30 | MG-485, MG-493 |
| S532 | Logging Cheat Sheet (OWASP Cheat Sheet Series) | official page | 2026-11-30 | MG-490 |
| S533 | CryptUnprotectData function (dpapi.h) | official page | 2026-11-30 | MG-491 |
| S534 | PRAGMA secure_delete (SQLite pragma statements) | official page | 2026-11-30 | MG-491 |
| S540 | Loudness Metering: 'EBU Mode' metering to supplement EBU R 128 lo... | full text | 2026-11-30 | MG-517 |
| S541 | Live 12 Reference Manual, 38 Computer Audio Resources and Strateg... | official page | 2026-11-30 | MG-518 |
| S542 | QCache Class (Qt Core, Qt 6) | official page | 2026-11-30 | MG-518 |
| S543 | Low Latency Audio (Windows drivers) | official page | 2026-11-30 | MG-519 |
| S550 | Result and Error Codes | official page | 2026-11-30 | MG-337 |
| S551 | FlushFileBuffers function (fileapi.h) | official page | 2026-11-30 | MG-337, MG-338 |
| S552 | All File Systems Are Not Created Equal: On the Complexity of Craf... | abstract | 2026-11-30 | MG-337, MG-338 |
| S553 | How SQLite Is Tested | official page | 2026-11-30 | MG-338, MG-339 |
| S554 | TerminateProcess function (processthreadsapi.h) | official page | 2026-11-30 | MG-339, MG-340 |
| S555 | QProcess Class (Qt 6) | official page | 2026-11-30 | MG-339, MG-340 |
| S556 | The Idempotency-Key HTTP Header Field (draft-ietf-httpapi-idempot... | official page | 2026-11-30 | MG-340, MG-341 |
| S557 | Streaming messages (Claude API documentation) | official page | 2026-11-30 | MG-341 |
| S560 | Live 12 Reference Manual: Editing MIDI, 10.1 The MIDI Note Editor... | official page | 2026-11-30 | MG-416 |
| S561 | QKeyEvent Class (Qt 6): isAutoRepeat | official page | 2026-11-30 | MG-416 |
| S562 | Live 12 Reference Manual: 6.10 Using the Editing Grid; Editing MI... | official page | 2026-11-30 | MG-417 |
| S563 | Fender Studio Pro Manual: The Grid (Quantize Panel, Rhythmic Valu... | official page | 2026-11-30 | MG-417 |
| S564 | Live 12 Reference Manual: Editing MIDI, 10.2 Zooming and Navigati... | official page | 2026-11-30 | MG-418 |
| S565 | QWheelEvent Class (Qt 6): angleDelta, pixelDelta, position | official page | 2026-11-30 | MG-418 |
| S566 | Live 12 Reference Manual: Editing MIDI, 10.5.2 Selecting Notes an... | official page | 2026-11-30 | MG-419 |
| S567 | Windows Desktop Design Guidelines: List Views (Usage patterns; Mu... | official page | 2026-11-30 | MG-419 |
| S568 | Live 12 Reference Manual: Editing MIDI, 10.4.1 Draw Mode | official page | 2026-11-30 | MG-420 |
| S569 | Logic Pro X User Guide: Add notes in the Piano Roll Editor | official page | 2026-11-30 | MG-420 |
| S570 | Live 12 Reference Manual: Arrangement View (6.11 Using the ...Tim... | official page | 2026-11-30 | MG-437 |
| S571 | Dialog controls (Windows apps design guidance) | official page | 2026-11-30 | MG-438 |
| S572 | MusicXML 4.0 Reference: the <harmony> element | official page | 2026-11-30 | MG-439 |
| S573 | Algorithms for discovering repeated patterns in multidimensional ... | bibliographic record | 2026-11-30 | MG-440 |
| S580 | Tool use with Claude (section: Pricing) | official page | 2026-11-30 | MG-361 |
| S581 | Tool search tool | official page | 2026-11-30 | MG-361 |
| S582 | Structured outputs (sections: JSON Schema limitations; Schema com... | official page | 2026-11-30 | MG-361 |
| S583 | Strict tool use | official page | 2026-11-30 | MG-361 |
| S584 | Tool Use (LM Studio OpenAI-compatible API) | official page | 2026-11-30 | MG-361 |
| S585 | Model Context Protocol specification 2025-06-18: Server features ... | official page | 2026-11-30 | MG-361 |
| S586 | Less is More: Optimizing Function Calling for LLM Execution on Ed... | abstract | 2026-11-30 | MG-361 |
| S590 | MoveFileExW function (winbase.h) | official page | 2026-11-30 | MG-332 |
| S591 | Write-Ahead Logging, section 5 Read-Only Databases | official page | 2026-11-30 | MG-332 |
| S592 | RFC 6901 JavaScript Object Notation (JSON) Pointer | full text | 2026-11-30 | MG-333 |
| S593 | Distributed Link Tracking and Object Identifiers | official page | 2026-11-30 | MG-334 |
| S594 | GetDiskFreeSpaceExW function (fileapi.h) | official page | 2026-11-30 | MG-335 |
| S595 | PRAGMA integrity_check and PRAGMA quick_check (SQLite pragma statements) | official page | 2026-11-30 | MG-335 |
| S596 | Technology Radar: Architectural fitness function | official page | 2026-11-30 | MG-336 |
| S600 | midiInOpen function (mmeapi.h) | official page | 2026-11-30 | MG-521 |
| S601 | MIM_DATA message (Mmsystem.h) | official page | 2026-11-30 | MG-521, MG-522 |
| S602 | Windows MIDI Services overview | official page | 2026-11-30 | MG-521, MG-523 |
| S603 | midiOutShortMsg function (mmeapi.h) | official page | 2026-11-30 | MG-523 |
| S604 | midiOutReset function (mmeapi.h) | official page | 2026-11-30 | MG-523 |
| S605 | Live 12 Reference Manual, 10.5.11 Quantizing Notes | official page | 2026-11-30 | MG-522 |
| S606 | Confirmations (Windows desktop design guidelines) | official page | 2026-11-30 | MG-524 |
| S607 | Wizards (Windows desktop design guidelines) | official page | 2026-11-30 | MG-524 |
| S608 | Understanding SC 4.1.3: Status Messages (WCAG 2.2) | official page | 2026-11-30 | MG-525 |
| S609 | QAccessible Class (Qt 6) | official page | 2026-11-30 | MG-525 |
| S610 | Live 12 Reference Manual: Editing MIDI, 10.5.4 Moving Notes and 1... | official page | 2026-11-30 | MG-421 |
| S611 | Logic Pro X User Guide: Move notes in the Piano Roll Editor | official page | 2026-11-30 | MG-421 |
| S612 | Live 12 Reference Manual: Editing MIDI, 10.5.1 Editing Notes (cop... | official page | 2026-11-30 | MG-422 |
| S613 | Logic Pro X User Guide: Copy notes in the Piano Roll Editor | official page | 2026-11-30 | MG-422 |
| S614 | Live 12 Reference Manual: Editing MIDI, 10.5.12 Editing Velocities | official page | 2026-11-30 | MG-423 |
| S615 | Logic Pro X User Guide: Edit note velocity in the Piano Roll Editor | official page | 2026-11-30 | MG-423 |
| S616 | MIDI 1.0 Control Change Messages (Data Bytes) | official page | 2026-11-30 | MG-424 |
| S617 | Live 12 Reference Manual: Clip Envelopes, 27.4 MIDI Controller Cl... | official page | 2026-11-30 | MG-424 |
| S618 | Live 12 Reference Manual: Editing MIDI, 10.6 Folding and Scales (... | official page | 2026-11-30 | MG-425 |
| S619 | Understanding Success Criterion 1.4.1: Use of Color (WCAG 2.2) | official page | 2026-11-30 | MG-425 |
| S620 | Logic Pro X User Guide (10.4): Edit arrangement markers | official page | 2026-11-30 | MG-442, MG-443 |
| S621 | Fender Studio Pro manual: Lock Tracks or Events | official page | 2026-11-30 | MG-443 |
| S622 | Progress Indicators Make a Slow System Less Insufferable | official page | 2026-11-30 | MG-444 |
| S623 | Considerations for Visualizing Comparison | official page | 2026-11-30 | MG-445 |
| S624 | PROV-DM: The PROV Data Model | official page | 2026-11-30 | MG-446 |
| S630 | Input Validation Cheat Sheet | official page | 2026-11-30 | MG-362 |
| S631 | Handle tool calls (tool_result blocks and is_error) | official page | 2026-11-30 | MG-362 |
| S633 | GNU make manual, 2.3 How make Processes a Makefile | official page | 2026-11-30 | MG-364 |
| S634 | git-rebase documentation (DESCRIPTION) | official page | 2026-11-30 | MG-365, MG-366 |
| S640 | QTimer Class (Qt 6) | official page | 2026-11-30 | MG-342, MG-343 |
| S641 | What is AutoSave? (Microsoft 365 support) | official page | 2026-11-30 | MG-342 |
| S642 | Help protect your files in case of a crash (Microsoft 365 support) | official page | 2026-11-30 | MG-343 |
| S643 | QElapsedTimer Class (Qt 6) | official page | 2026-11-30 | MG-343 |
| S644 | Checkpoint a database (sqlite3_wal_checkpoint_v2) | official page | 2026-11-30 | MG-344 |
| S645 | PRAGMA journal_size_limit and PRAGMA wal_checkpoint (SQLite pragm... | official page | 2026-11-30 | MG-344 |
| S646 | WM_QUERYENDSESSION message (WinUser.h) | official page | 2026-12-01 | MG-345 |
| S647 | QGuiApplication Class (Qt 6): session management, commitDataRequest | official page | 2026-12-01 | MG-345 |
| S648 | Application Recovery and Restart (Win32) | official page | 2026-12-01 | MG-346 |
| S649 | Registering for Application Recovery (Win32) | official page | 2026-12-01 | MG-346 |
| S650 | git-merge-base: find as good common ancestors as possible for a m... | official page | 2026-11-30 | MG-377 |
| S651 | Atomic Commit In SQLite | official page | 2026-11-30 | MG-377 |
| S652 | Pro Git, section 10.2 Git Internals - Git Objects | official page | 2026-11-30 | MG-377, MG-381 |
| S653 | PROV-DM: The PROV Data Model (W3C Recommendation) | official page | 2026-11-30 | MG-378 |
| S654 | GNU Emacs Manual, section Undo | official page | 2026-11-30 | MG-379 |
| S655 | git-tag: create, list, delete or verify tags | official page | 2026-11-30 | MG-380 |
| S656 | git-branch: list, create, or delete branches | official page | 2026-11-30 | MG-381 |
| S657 | git-check-ref-format: ensures that a reference name is well formed | official page | 2026-11-30 | MG-380 |
| S660 | General MIDI Level 1 (GM1) specification page | official page | 2026-12-01 | MG-426 |
| S661 | MIDI Chapter Three: Non-code MIDI Extensions (General MIDI) | official page | 2026-12-01 | MG-426 |
| S662 | Qt Namespace (Qt 6): Qt::BrushStyle enum | official page | 2026-12-01 | MG-427 |
| S663 | Track changes in Word | official page | 2026-12-01 | MG-427 |
| S664 | Live 12 Reference Manual: Arrangement View, 6.2 Navigation and Zo... | official page | 2026-12-01 | MG-428 |
| S665 | Logic Pro X User Guide: Control how windows change as the playhea... | official page | 2026-12-01 | MG-428 |
| S666 | GetSystemMetrics function (winuser.h): SM_REMOTESESSION and SM_RE... | official page | 2026-12-01 | MG-429 |
| S667 | Qt for Windows - Graphics Acceleration (dynamic OpenGL loading, s... | official page | 2026-12-01 | MG-429 |
| S668 | QPainter Class (Qt 6): Performance section | official page | 2026-12-01 | MG-430 |
| S669 | Nested Containment List (NCList): a new algorithm for acceleratin... | abstract | 2026-12-01 | MG-430 |
| S670 | Presentation Model | official page | 2026-12-01 | MG-392 |
| S671 | QAction Class (Qt 6 documentation) | official page | 2026-12-01 | MG-392 |
| S672 | Tabs, Used Right | official page | 2026-12-01 | MG-393 |
| S673 | QTabBar Class (Qt 6 documentation) | official page | 2026-12-01 | MG-393 |
| S674 | Wizards: Definition and Design Recommendations | official page | 2026-12-01 | MG-394 |
| S675 | Designing Empty States in Complex Applications: 3 Guidelines | official page | 2026-12-01 | MG-394 |
| S676 | QDockWidget Class (Qt 6 documentation) | official page | 2026-12-01 | MG-395 |
| S677 | Customization vs. Personalization in the User Experience | official page | 2026-12-01 | MG-395 |
| S678 | Live 12 Reference Manual: Live Concepts, 3.1 The Control Bar and ... | official page | 2026-12-01 | MG-396 |
| S679 | Understanding Success Criterion 1.4.2: Audio Control (WCAG 2.2) | official page | 2026-12-01 | MG-396 |
| S680 | Principles of Mixed-Initiative User Interfaces | full text | 2026-12-01 | MG-367, MG-370, MG-371 |
| S681 | A model for types and levels of human interaction with automation | bibliographic record | 2026-12-01 | MG-367, MG-368, MG-369 |
| S682 | About protected branches | official page | 2026-12-01 | MG-368 |
| S683 | Building effective agents | official page | 2026-12-01 | MG-369 |
| S684 | Sagas | full text | 2026-12-01 | MG-370 |
| S685 | Cancellation in Managed Threads | official page | 2026-12-01 | MG-371 |
| S686 | std::stop_token | official page | 2026-12-01 | MG-371 |
| S690 | Understanding Success Criterion 2.1.1: Keyboard (WCAG 2.2) | official page | 2026-12-01 | MG-531 |
| S691 | WAI-ARIA Authoring Practices Guide: Grid Pattern (keyboard intera... | official page | 2026-12-01 | MG-531 |
| S692 | Understanding Success Criterion 1.4.3: Contrast (Minimum) (WCAG 2.2) | official page | 2026-12-01 | MG-533 |
| S693 | High DPI Desktop Application Development on Windows | official page | 2026-12-01 | MG-534 |
| S694 | Text scaling (Windows apps) | official page | 2026-12-01 | MG-534 |
| S700 | VACUUM (SQLite SQL language reference): VACUUM with an INTO clause | official page | 2026-12-01 | MG-347 |
| S701 | MoveFileExW function (winbase.h) | official page | 2026-12-01 | MG-347 |
| S702 | Removing backup snapshots (restic documentation) | official page | 2026-12-01 | MG-348 |
| S703 | Back up your Mac with Time Machine (Apple Support) | official page | 2026-12-01 | MG-348 |
| S704 | Database File Format (SQLite): 1.3 The Database Header | official page | 2026-12-01 | MG-349 |
| S705 | git-fsck documentation | official page | 2026-12-01 | MG-349 |
| S706 | System Error Codes (0-499) (WinError.h) | official page | 2026-12-01 | MG-350 |
| S707 | File Locking And Concurrency In SQLite Version 3 | official page | 2026-12-01 | MG-350 |
| S708 | TerminateProcess function (processthreadsapi.h) | official page | 2026-12-01 | MG-351 |
| S709 | FlushFileBuffers function (fileapi.h) | official page | 2026-12-01 | MG-351 |
| S710 | ListItem Control Type (UI Automation) | official page | 2026-12-01 | MG-530 |
| S711 | QAccessibleInterface Class (Qt 6) | official page | 2026-12-01 | MG-530 |
| S712 | Text scaling (Windows apps) | official page | 2026-12-01 | MG-535 |
| S713 | SystemParametersInfoW function (winuser.h): SPI_GETCLIENTAREAANIM... | official page | 2026-12-01 | MG-536 |
| S714 | QAccessibleAnnouncementEvent Class (Qt 6) | official page | 2026-12-01 | MG-537 |
| S715 | Keyboard (Windows UX guidelines for Win32 apps) | official page | 2026-12-01 | MG-538 |
| S720 | Visibility of System Status (Usability Heuristic #1) | full text | 2026-12-01 | MG-397 |
| S721 | Status Bars (Design basics), Windows app design guidelines | official page | 2026-12-01 | MG-397 |
| S722 | Logic Pro 10.2.1 Help: Inspector | official page | 2026-12-01 | MG-398 |
| S723 | Maintain Consistency and Adhere to Standards (Usability Heuristic... | full text | 2026-12-01 | MG-399 |
| S724 | Understanding Success Criterion 4.1.3: Status Messages (WCAG 2.2) | official page | 2026-12-01 | MG-400 |
| S725 | Windows Terminal Command Palette | official page | 2026-12-01 | MG-401 |
| S760 | QSplitter Class (Qt 6) | official page | 2026-12-01 | MG-402 |
| S761 | Screen sizes and breakpoints for responsive design (Windows apps) | official page | 2026-12-01 | MG-402 |
| S762 | Icons in Windows apps | official page | 2026-12-01 | MG-403 |
| S763 | QIconEngine Class (Qt 6) | official page | 2026-12-01 | MG-403 |
| S764 | UPSERT (SQLite SQL language) | official page | 2026-12-01 | MG-404 |
| S765 | Store and retrieve settings and other app data (Windows apps) | official page | 2026-12-01 | MG-404 |
| S766 | Positioning Objects on Multiple Display Monitors (Win32 apps) | official page | 2026-12-01 | MG-405 |
| S767 | QScreen Class (Qt 6) | official page | 2026-12-01 | MG-405 |
| S730 | git-switch documentation (DESCRIPTION, OPTIONS --merge and --disc... | official page | 2026-12-01 | MG-382 |
| S731 | git-diff documentation (OPTIONS -M/--find-renames similarity index) | official page | 2026-12-01 | MG-383 |
| S732 | git-merge-file documentation (DESCRIPTION, OPTIONS) | official page | 2026-12-01 | MG-384 |
| S733 | Visual Studio Code documentation: Merge conflicts (3-way merge ed... | official page | 2026-12-01 | MG-385 |
| S734 | git-revert documentation (DESCRIPTION, EXAMPLES) | official page | 2026-12-01 | MG-386 |
| S740 | Claude API errors (HTTP errors; Retries) | official page | 2026-12-01 | MG-372 |
| S741 | RFC 9110 HTTP Semantics, section 9.2.2 Idempotent Methods | official page | 2026-12-01 | MG-372 |
| S742 | Timeouts, retries, and backoff with jitter (Amazon Builders' Libr... | official page | 2026-12-01 | MG-372 |
| S743 | File Locking And Concurrency In SQLite Version 3 | official page | 2026-12-01 | MG-373 |
| S744 | Event Sourcing | official page | 2026-12-01 | MG-374 |
| S745 | Writing effective tools for agents - with agents | official page | 2026-12-01 | MG-375 |
| S750 | PROCESS_MEMORY_COUNTERS_EX structure (psapi.h) | official page | 2026-12-01 | MG-542 |
| S751 | GetSystemTimes function (processthreadsapi.h) | official page | 2026-12-01 | MG-542 |
| S752 | Standard MIDI File (SMF) Format Description (fdd000119) | official page | 2026-12-01 | MG-543 |
| S753 | PCG: A Family of Simple Fast Space-Efficient Statistically Good A... | publisher page | 2026-12-01 | MG-543 |
| S754 | Measure performance with the RAIL model | official page | 2026-12-01 | MG-544, MG-545 |
| S755 | Acquiring high-resolution time stamps | official page | 2026-12-01 | MG-544, MG-545 |
| S756 | Response Times: The 3 Important Limits | official page | 2026-12-01 | MG-545 |
| S757 | QCoreApplication Class (Qt 6): sendEvent and postEvent | official page | 2026-12-01 | MG-545 |
| S758 | EXPLAIN QUERY PLAN | official page | 2026-12-01 | MG-546 |
| S759 | The SQLite Query Optimizer Overview | official page | 2026-12-01 | MG-546 |
| S770 | ALTER TABLE | official page | 2026-12-01 | MG-352 |
| S771 | APPNOTE.TXT - .ZIP File Format Specification, version 6.3.10 | official page | 2026-12-01 | MG-353, MG-354 |
| S772 | Naming Files, Paths, and Namespaces | official page | 2026-12-01 | MG-354 |
| S773 | A better zip bomb | abstract | 2026-12-01 | MG-354 |
| S774 | Recommendation for Password-Based Key Derivation: Part 1: Storage... | abstract | 2026-12-01 | MG-355 |
| S780 | Keyboard accessibility - Windows apps | official page | 2026-12-01 | MG-539 |
| S781 | Understanding Success Criterion 2.1.2: No Keyboard Trap (WCAG 2.2) | official page | 2026-12-01 | MG-539, MG-541 |
| S782 | Understanding Success Criterion 1.3.3: Sensory Characteristics (W... | official page | 2026-12-01 | MG-539 |
| S783 | Contrast themes - Windows apps | official page | 2026-12-01 | MG-540 |
| S784 | Change color contrast in Windows | official page | 2026-12-01 | MG-540 |
| S785 | QEvent Class (Qt 6): QEvent::ShortcutOverride | official page | 2026-12-01 | MG-541 |
| S790 | Non-Determinism of "Deterministic" LLM Settings | abstract | 2026-12-01 | MG-494 |
| S791 | Idempotent requests (Stripe API reference) | official page | 2026-12-01 | MG-494 |
| S792 | Events and Event History (Temporal documentation) | official page | 2026-12-01 | MG-494 |
| S793 | Parallel tool use (Claude Platform documentation) | official page | 2026-12-01 | MG-496 |
| S794 | Mocks Aren't Stubs | official page | 2026-12-01 | MG-496 |
| S768 | QSettings Class (Qt 6) | official page | 2026-12-01 | MG-406 |
| S769 | QMainWindow Class (Qt 6) | official page | 2026-12-01 | MG-406 |
| S800 | Prompting best practices: Structure prompts with XML tags (Claude... | official page | 2026-12-01 | MG-447, MG-449 |
| S801 | Naming Files, Paths, and Namespaces (Win32 apps) | official page | 2026-12-01 | MG-448 |
| S802 | Trojan Source: Invisible Vulnerabilities | abstract | 2026-12-01 | MG-449 |
| S803 | UTS #55: Unicode Source Code Handling (Version 2, Revision 5) | official page | 2026-12-01 | MG-449 |
| S804 | Right to erasure (UK GDPR guidance) | official page | 2026-12-01 | MG-450 |
| S805 | SQL Language Expressions: The LIKE, GLOB, REGEXP, MATCH, and extr... | official page | 2026-12-01 | MG-450 |
| S806 | Designing Creative AI Partners with COFI: A Framework for Modelin... | abstract | 2026-12-01 | MG-451 |
| S807 | People + AI Guidebook: Explainability + Trust | official page | 2026-12-01 | MG-451 |
| S810 | Preventing User Errors: Avoiding Conscious Mistakes | official page | 2026-12-01 | MG-452 |
| S811 | Ableton Live 12 Reference Manual: MIDI Tools | official page | 2026-12-01 | MG-453 |
| S812 | Reviewing proposed changes in a pull request (GitHub Docs) | official page | 2026-12-01 | MG-454 |
| S813 | Language Models Don't Always Say What They Think: Unfaithful Expl... | abstract | 2026-12-01 | MG-455 |
| S814 | PROV-DM: The PROV Data Model | official page | 2026-12-01 | MG-456 |
| S815 | QThreadPool Class (Qt 6) | official page | 2026-12-01 | MG-547 |
| S816 | Threads and QObjects (Qt 6) | official page | 2026-12-01 | MG-547 |
| S817 | TerminateThread function (processthreadsapi.h) | official page | 2026-12-01 | MG-547 |
| S818 | Memory Limits for Windows and Windows Server Releases | official page | 2026-12-01 | MG-548 |
| S819 | Detecting the Remote Desktop Services environment | official page | 2026-12-01 | MG-549 |
| S820 | QSpinBox Class (Qt Widgets, Qt 6 documentation) | official page | 2026-12-01 | MG-457 |
| S821 | User Control and Freedom (Usability Heuristic #3) | official page | 2026-12-01 | MG-459 |
| S822 | Guidelines for progress controls - Windows apps | official page | 2026-12-01 | MG-460 |
| S823 | Confirmation Dialogs Can Prevent User Errors (If Not Overused) | official page | 2026-12-01 | MG-461 |
| S830 | People + AI Guidebook: Errors + Graceful Failure | official page | 2026-12-01 | MG-462 |
| S831 | Token counting (Claude Platform documentation) | official page | 2026-12-01 | MG-463 |
| S832 | Confirmation Dialogs Can Prevent User Errors (If Not Overused) | official page | 2026-12-01 | MG-464 |
| S833 | Understanding SC 4.1.3: Status Messages (Level AA), WCAG 2.2 | official page | 2026-12-01 | MG-465 |
| S840 | HAX Toolkit Guideline 1: Make clear what the system can do | official page | 2026-12-01 | MG-467 |
| S841 | Cards: UI-Component Definition | official page | 2026-12-01 | MG-468 |
| S842 | HAX Toolkit Guideline 11: Make clear why the system did what it did | official page | 2026-12-01 | MG-468, MG-471 |
| S843 | Guidelines for progress controls (Windows apps) | official page | 2026-12-01 | MG-469 |
| S844 | Understanding Success Criterion 2.5.8: Target Size (Minimum) (WCA... | official page | 2026-12-01 | MG-470 |
| S845 | IPTC Photo Metadata User Guide: Applying Metadata to AI-generated... | official page | 2026-12-01 | MG-471 |
| S850 | People + AI Guidebook: Explainability + Trust | official page | 2026-12-01 | MG-472 |
| S851 | Visual Studio Code documentation: Code navigation and editing (Er... | official page | 2026-12-01 | MG-472 |
| S852 | PROV-O: The PROV Ontology | official page | 2026-12-01 | MG-473 |
| S853 | About merge conflicts (GitHub Docs) | official page | 2026-12-01 | MG-474 |
| S854 | About pull request reviews (GitHub Docs) | official page | 2026-12-01 | MG-475 |
| S855 | Event Sourcing pattern (Azure Architecture Center) | official page | 2026-12-01 | MG-476 |
| S860 | Search User Interfaces, Chapter 8: Integrating Navigation with Se... | full text | 2026-12-01 | MG-477 |
| S861 | Understanding Success Criterion 4.1.3: Status Messages (WCAG 2.2) | official page | 2026-12-01 | MG-477 |
| S862 | DAGs: Control Flow - Trigger Rules and Branching (Apache Airflow ... | official page | 2026-12-01 | MG-478 |
| S863 | Using jobs in a workflow: Defining prerequisite jobs (GitHub Docs... | official page | 2026-12-01 | MG-478 |
| S864 | The Power of Defaults | official page | 2026-12-01 | MG-479 |
| S866 | TestCoverage | official page | 2026-12-01 | MG-480 |
| S867 | Qt Test Overview (Qt 6 documentation) | official page | 2026-12-01 | MG-481 |
| S870 | git-log: show commit logs | official page | 2026-12-01 | MG-387 |
| S871 | Pro Git, section 5.3 Distributed Git - Maintaining a Project | official page | 2026-12-01 | MG-388 |
| S872 | SQLite: VACUUM | official page | 2026-12-01 | MG-389 |
| S873 | git-gc: cleanup unnecessary files and optimize the local repository | official page | 2026-12-01 | MG-389 |
| S874 | git-bundle: move objects and refs by archive | official page | 2026-12-01 | MG-390 |
| S880 | Filters vs. Facets: Definitions | official page | 2026-12-01 | MG-497 |
| S881 | git-diff Documentation (--color-moved) | official page | 2026-12-01 | MG-498 |
| S882 | Staging and committing changes (Review changes with the diff editor) | official page | 2026-12-01 | MG-499 |
| S883 | Recommendation ITU-R BS.1770: Algorithms to measure audio program... | official page | 2026-12-01 | MG-500 |
| S884 | Pre-Roll and Post-Roll (WaveLab Cast 2 help) | official page | 2026-12-01 | MG-501 |
| S890 | Evaluation of measurement data - Guide to the expression of uncer... | full text | 2026-12-01 | MG-502 |
| S891 | Web Annotation Data Model | official page | 2026-12-01 | MG-503 |
| S892 | Deep reinforcement learning from human preferences | abstract | 2026-12-01 | MG-504 |
| S893 | AI Chains: Transparent and Controllable Human-AI Interaction by C... | abstract | 2026-12-01 | MG-505 |
| S894 | The Use of MMR, Diversity-Based Reranking for Reordering Document... | full text | 2026-12-01 | MG-506 |
| S900 | git-branch: list, create, or delete branches | official page | 2026-12-01 | MG-507 |
| S901 | Logic Pro 10.1 Help: Create and save comps | official page | 2026-12-01 | MG-508 |
| S902 | git-add: add file contents to the index (patch mode) | official page | 2026-12-01 | MG-508 |
| S903 | User Control and Freedom (Usability Heuristic #3) | official page | 2026-12-01 | MG-509 |
| S904 | RFC 8493: The BagIt File Packaging Format (V1.0) | full text | 2026-12-01 | MG-510 |
| S905 | CreateHardLinkW function (winbase.h) | official page | 2026-12-01 | MG-510 |
| S906 | Human-Centered Artificial Intelligence: Reliable, Safe & Trustworthy | abstract | 2026-12-01 | MG-511 |
| S910 | Terminating a Process (Win32 apps) | official page | 2026-12-01 | MG-558, MG-559, MG-560, MG-561, MG-562 |
| S911 | Crash-Only Software | abstract | 2026-12-01 | MG-558, MG-559, MG-560 |
| S912 | Torturing Databases for Fun and Profit | abstract | 2026-12-01 | MG-558, MG-561, MG-562 |
| S913 | ARIES: A Transaction Recovery Method Supporting Fine-Granularity ... | bibliographic record | 2026-12-01 | MG-561 |
| S920 | How AccessCheck Works | official page | 2026-12-01 | MG-563 |
| S921 | Database File Format (section 4, The Write-Ahead Log) | official page | 2026-12-01 | MG-564 |
| S922 | Finding and Reproducing Heisenbugs in Concurrent Programs | full text | 2026-12-01 | MG-565 |
| S923 | A Randomized Scheduler with Probabilistic Guarantees of Finding Bugs | abstract | 2026-12-01 | MG-565 |
| S924 | Regulation (EU) 2016/679 (General Data Protection Regulation), Ar... | full text | 2026-12-01 | MG-566 |
| S925 | Single File Database | official page | 2026-12-01 | MG-567 |
| S930 | 10 Things To Know About Task Times | official page | 2026-12-01 | MG-552 |
| S931 | Success Rate: The Simplest Usability Metric | official page | 2026-12-01 | MG-552 |
| S932 | Local-first software: you own your data, in spite of the cloud | full text | 2026-12-01 | MG-553 |
| S933 | Flexibility and Efficiency of Use (Usability Heuristic #7) | official page | 2026-12-01 | MG-554 |
| S940 | ctest(1) command-line reference | official page | 2026-12-01 | MG-570 |
| S941 | SKIP_RETURN_CODE test property | official page | 2026-12-01 | MG-570 |
| S942 | gh run view | official page | 2026-12-01 | MG-570 |
| S970 | Qt for Windows - Deployment | official page | 2026-12-01 | MG-579 |
| S971 | Redistribute Visual C++ Files | official page | 2026-12-01 | MG-579 |
| S972 | Windows Sandbox | official page | 2026-12-01 | MG-579 |
| S990 | List Models (Claude API reference) | official page | 2026-12-01 | MG-583, MG-587, MG-588, MG-590, MG-591 |
| S991 | Get a Model (Claude API reference) | official page | 2026-12-01 | MG-583, MG-588, MG-590 |
| S992 | Context windows (Claude Platform documentation) | official page | 2026-12-01 | MG-583, MG-588, MG-590 |
| S993 | Effort (Claude Platform documentation) | official page | 2026-12-01 | MG-583, MG-588 |
| S994 | LM Studio REST API: List models (GET /api/v1/models) | official page | 2026-12-01 | MG-583, MG-589 |
| S995 | Command Palette (VS Code extension UX guidelines) | official page | 2026-12-01 | MG-583, MG-598 |
| S996 | Walkthroughs (VS Code extension UX guidelines) | official page | 2026-12-01 | MG-583, MG-599, MG-603 |
| S997 | Views (VS Code extension UX guidelines), including Welcome views | official page | 2026-12-01 | MG-583, MG-584, MG-597, MG-599, MG-605 |
| S998 | User interface (Visual Studio Code documentation) | official page | 2026-12-01 | MG-583, MG-584, MG-597, MG-598 |
| S999 | Custom layout (Visual Studio Code documentation) | official page | 2026-12-01 | MG-583, MG-584, MG-596, MG-597 |
| S1000 | Onboarding Tutorials vs. Contextual Help | official page | 2026-12-01 | MG-583, MG-599, MG-603, MG-605 |
| S1001 | Mobile-App Onboarding: An Analysis of Components and Techniques | official page | 2026-12-01 | MG-583, MG-586, MG-606 |
| S1002 | Errors + Graceful Failure (People + AI Guidebook) | official page | 2026-12-01 | MG-583, MG-586, MG-590, MG-592, MG-595 |
| S1003 | Onboarding (Apple Human Interface Guidelines) | official page | 2026-12-01 | MG-583, MG-585, MG-586, MG-599, MG-603, MG-606 |
| S1004 | Tab View (Windows apps design guidance) | official page | 2026-12-01 | MG-583, MG-596, MG-597, MG-608 |
| S1005 | Teaching tips (Windows apps design guidance) | official page | 2026-12-01 | MG-583, MG-599, MG-603, MG-605 |
| S1006 | Bitwig Studio User Guide: The Window Body | official page | 2026-12-01 | MG-583, MG-584, MG-597 |
| S1007 | Bitwig Studio User Guide: The Window Footer | official page | 2026-12-01 | MG-583, MG-584, MG-597 |
| S1008 | A Survey of Software Learnability: Metrics, Methodologies and Guidelines | abstract | 2026-12-01 | MG-583, MG-584, MG-597, MG-598, MG-602, MG-607 |
| S1009 | Mental Models (People + AI Guidebook) | official page | 2026-12-01 | MG-583, MG-584, MG-585, MG-586, MG-592, MG-602, MG-604 |
| S1030 | List Models | official page | 2026-12-01 | MG-587, MG-588 |
| S1031 | Claude API errors | official page | 2026-12-01 | MG-587 |
| S1032 | Models overview | official page | 2026-12-01 | MG-588 |
| S1033 | Effort | official page | 2026-12-01 | MG-588 |
| S1040 | List Models (LM Studio REST API v1) | official page | 2026-12-01 | MG-589 |
| S1041 | REST API v0 (LM Studio) | official page | 2026-12-01 | MG-589 |
| S1042 | Understanding Success Criterion 4.1.3: Status Messages | official page | 2026-12-01 | MG-590 |
| S1043 | CredDeleteW function (wincred.h) | official page | 2026-12-01 | MG-591 |
| S1060 | Menus and context menus - Windows apps | official page | 2026-12-01 | MG-594 |
| S1061 | QContextMenuEvent Class | official page | 2026-12-01 | MG-594 |
| S1062 | HAX Toolkit Design Library: Guidelines for Human-AI Interaction (... | official page | 2026-12-01 | MG-594, MG-595 |
| S1063 | QStatusBar Class | official page | 2026-12-01 | MG-595 |
| S1064 | Visibility of System Status (Usability Heuristic #1) | official page | 2026-12-01 | MG-595 |
| S1065 | Guidelines for progress controls - Windows apps | official page | 2026-12-01 | MG-595 |
| S1100 | ComposerX: Multi-Agent Symbolic Music Composition with LLMs | abstract | 2026-12-02 | MG-614 |
| S1101 | MuseCoco: Generating Symbolic Music from Text | abstract | 2026-12-02 | MG-619, MG-625, MG-637 |
| S1102 | CoComposer: LLM Multi-agent Collaborative Music Composition | abstract | 2026-12-02 | MG-614 |
| S1103 | ByteComposer: a Human-like Melody Composition Method based on Lan... | abstract | 2026-12-02 | MG-633 |
| S1104 | ChatMusician: Understanding and Generating Music Intrinsically with LLM | abstract | 2026-12-02 | MG-628 |
| S1105 | Can LLMs "Reason" in Music? An Evaluation of LLMs' Capability of ... | abstract | 2026-12-02 | MG-613, MG-628 |
| S1106 | Exploring GPT's Ability as a Judge in Music Understanding | abstract | 2026-12-02 | MG-625 |
| S1107 | CSyMR: Benchmarking Compositional Music Information Retrieval in ... | abstract | 2026-12-02 | MG-626, MG-627 |
| S1108 | Libretto: Giving LLM Agents a Sense of Musical Structure | abstract | 2026-12-02 | MG-613, MG-619, MG-622 |
| S1109 | Self-Refine: Iterative Refinement with Self-Feedback | abstract | 2026-12-02 | MG-625 |
| S1110 | Large Language Models Cannot Self-Correct Reasoning Yet | abstract | 2026-12-02 | MG-625 |
| S1111 | The algorithmic nature of song-sequencing: statistical regulariti... | abstract | 2026-12-02 | MG-629 |
| S1112 | An album is a story: Feature arcs in sequences of tracks | abstract | 2026-12-02 | MG-629, MG-630 |
| S1113 | Automatic Album Sequencing | abstract | 2026-12-02 | MG-629 |
| S1114 | Hooked: A Game for Discovering What Makes Music Catchy | abstract | 2026-12-02 | MG-615, MG-623, MG-632 |
| S1115 | Corpus Analysis Tools for Computational Hook Discovery | abstract | 2026-12-02 | MG-623 |
| S1116 | On Repeat: How Music Plays the Mind | publisher page | 2026-12-02 | MG-615, MG-630 |
| S1117 | Judging LLM-as-a-Judge with MT-Bench and Chatbot Arena | abstract | 2026-12-02 | MG-631 |
| S1118 | Large Language Models are not Fair Evaluators | abstract | 2026-12-02 | MG-631 |
| S1119 | Judging the Judges: A Systematic Study of Position Bias in LLM-as-a-Judge | abstract | 2026-12-02 | MG-631 |
| S1120 | The melodic-harmonic 'divorce' in rock | abstract | 2026-12-02 | MG-620, MG-621, MG-623, MG-635 |
| S1121 | Statistical Analysis of Harmony and Melody in Rock Music | bibliographic record | 2026-12-02 | MG-623, MG-635 |
| S1122 | MM algorithms for generalized Bradley-Terry models | abstract | 2026-12-02 | MG-632 |
| S1123 | sccache - Shared Compilation Cache (README) | official page | 2026-12-02 | MG-639 |
| S1124 | <LANG>_COMPILER_LAUNCHER (target property) | official page | 2026-12-02 | MG-639 |
| S1125 | CMAKE_MSVC_DEBUG_INFORMATION_FORMAT | official page | 2026-12-02 | MG-639 |
| S1126 | Qwen3.8-27B model card (thinking control) | official page | 2026-12-02 | MG-625, MG-642 |
| S1127 | Batch processing (Message Batches API) | official page | 2026-12-02 | MG-633 |
| S1128 | How-to guides (Diataxis) | official page | 2026-12-02 | MG-640 |
| S1250 | Lo-fi Today | full text | 2026-12-03 | MG-635 |
| S1251 | Beats to Relax/Study To: Contradiction and Paradox in Lofi Hip Hop | abstract | 2026-12-03 | MG-635 |
| S1252 | Swing Rhythm in Classic Drum Breaks From Hip-Hop's Breakbeat Canon | abstract | 2026-12-03 | MG-635 |
| S1253 | Shaping rhythm: timing and sound in five groove-based genres | full text | 2026-12-03 | MG-635 |
| S1254 | Visualizing trap beats with the Groove Pizza | official page | 2026-12-03 | MG-635 |
| S1255 | Good things come in threes: triplet flow in recent hip-hop music | abstract | 2026-12-03 | MG-635 |
| S1256 | Reverse Extensions and Multi-Layered Experiences of Harmony in Drake's Harmonic Loops | abstract | 2026-12-03 | MG-635 |
| S1257 | Embracing Ambiguity in the Analysis of Form in Pop/Rock Music, 1982-1991 | full text | 2026-12-03 | MG-635 |
| S1258 | A corpus analysis of rock harmony | abstract | 2026-12-03 | MG-635 |
| S1259 | What Is a Paraphrase? | full text | 2026-12-05 | MG-713 |
| S1260 | Pitch Distributions in Melodies and Harmonies of Major and Minor Keys (key-finding profiles) | bibliographic record | 2026-12-06 | MG-876 |

## URL equivalences

Plan URLs in the section-3 table that differ from the registered URL of the same document. All other plan URLs equal
a registered URL (ignoring scheme, `www.`, trailing slash and fragment) or the `https://doi.org/` form of a registered
DOI (Amershi et al. via S310).

| Plan URL | Source | Reason |
|---|---|---|
| (https://research.google/pubs/ai-song-contest-human-ai-co-creation-in-songwriting/) | S326 | Google Research publication record of the same paper; the register cites the arXiv full text. The record was re-read on 2026-11-30 and confirms 13 teams and 61 participants. |
| (https://support.apple.com/en-lamr/guide/logicpro/lgcpa158ef77/10.7/mac/11.0) | S322 | Locale and version-pinned (10.7) URL of the same Apple article; it now redirects to the current Logic Pro 13.0 guide recorded in S322. Automated fetches of this URL returned navigation only (two more retries in MG-316); the content was read by the lead in a browser. |

## Primary music co-creation studies

Empirical studies of people making music with a generative AI system. Studies that share authors (Huang, Cai, Louie,
Terry: S326, S327, S328, S332) are not fully independent; see finding R-06.

| Source | Study design | Population | What it supports |
|---|---|---|---|
| S326 | Post-contest survey with inductive thematic analysis (full text) | 13 teams, 61 participants of the 2020 AI Song Contest | Modular per-part generation, generate-and-curate, need for steerable and decomposable tools |
| S327 | Needfinding plus summative comparison of a steering interface (abstract only) | Novice composers (sample not verified) | Scoped steering and a bounded set of alternatives; overload from unbounded generation |
| S328 | Qualitative lab study of pairs composing with and without AI (abstract only) | 30 participants in 15 pairs | AI output as a discardable starting point and social safety net |
| S329 | Iterative design with several user studies (abstract only) | 104 video creators across studies | Conditioning on the user's own example material; partial regeneration |
| S330 | Exploratory case studies with thematic analysis (abstract only) | Music creators; number of cases not verified | Choice of what to delegate; ethical and provenance concerns |
| S331 | Mixed-methods field study, SUS, adapted CSI and TAM (full text of the arXiv version) | 18 hobbyist and professional composers in a DAW | Desire for far more control than one generation parameter; repeated regeneration and curation |
| S332 | Within-subjects composer study plus crowdsourced listener study (full text of the preprint) | Composers, largely non-musicians; online listeners | Section-wise steering raises ownership and control; model and interface improvements are complementary |
| S456 | Single-session user study, questionnaires and semi-structured interviews (full text) | 17 music producers | Need for explicit tempo, key and length control, partial re-generation and editing in the editor |
| S457 | Four-week ecological evaluation with journals, logs and interviews (full text) | 8 practising musicians | User-seeded material, harvesting fragments, ownership through effort |

## Decision map

Each row: decision (paraphrasing the approved plan), the sources it rests on, a falsifiable test hypothesis and the
owning features. D-301..D-313 correspond one-to-one to the 13 rows of the section-3 table. A decision whose sources
are vendor documentation rests on documented intent, not on usability evidence.

| ID | Decision | Sources | Test hypothesis | Owners |
|---|---|---|---|---|
| D-301 | Set expectations, show scope, support correction, dismissal, control and granular feedback for every AI action | S310, S311, S312 | Start, revise, reject, pause and recover journeys each reach their end state with the scope and status visible at every step; a consent or status test fails if any AI result is applied without an explicit user action | MG-304, MG-459, MG-486 |
| D-302 | Visibility of status, familiar language, error prevention, undo and progressive disclosure across the studio | S313, S314, S380, S381 | A heuristic review using the 10 heuristics plus the complex-application guidance finds no severity-3 or 4 problem left unassigned to a feature, and the click/task baseline does not regress | MG-305, MG-309, MG-314 |
| D-303 | Preserve creative control: generate alternatives, iterate with audition and editing | S326 | A candidate can be generated for one track and bar range, auditioned A/B and edited before approval; the owner walkthrough is reported separately and is not proof of usability | MG-307, MG-457, MG-500 |
| D-304 | Multi-clip style editing with an active layer, focus mode, audition and visible ghost layers | S320 | With several tracks shown, edits affect only the active track unless explicit multitrack mode is on | MG-306, MG-413, MG-412 |
| D-305 | Active part scope and explicit multi-part editing conventions | S321 | Hit testing on an overlapping note of a non-active track does not select it by default; explicit mode selects it | MG-306, MG-414, MG-415 |
| D-306 | Named alternatives and restore without losing the original; bounded backups, revert with confirmation, main line never removed | S322 | Restoring a version creates a new revision and the previous head remains reachable; deleting the main branch is refused; automatic backups are bounded | MG-380, MG-386, MG-389 |
| D-307 | Colour plus noncolour cues, keyboard operability and contrast as desktop design targets, not a conformance claim | S335, S388, S336, S389 | Every token pair meets its contrast target; each colour-coded state also has a pattern, outline, icon or text; no document claims WCAG conformance | MG-308, MG-532, MG-533 |
| D-308 | QAccessible interfaces and an accessible equivalent note list for the custom-painted piano roll | S337, S338, S340 | Every note in the roll is reachable and editable through the accessible note list with a keyboard only; UI Automation exposes names and roles | MG-529, MG-530 |
| D-309 | Shared scene and render backend, viewport-relative drawing, optional GPU acceleration | S450, S451, S452 | The raster backend renders the 100k-note fixture within the documented targets on the reference host or the shortfall is reported; the accelerated backend produces equivalent hit-test results | MG-407, MG-411, MG-429 |
| D-310 | QRhiWidget is research only: newer Qt and limited QRhi compatibility; not mandated | S453, S465 | The piano roll builds and runs on the Qt 6.5 baseline without QRhi headers; the render ADR lists the supported Qt matrix | MG-407 |
| D-311 | Local transaction durability with WAL and synchronous FULL; consistent backups that include committed WAL data | S360, S361, S363 | Effective pragmas read back as wal/FULL/foreign_keys=1; a backup taken while WAL holds committed frames restores them; fault-injection crashes lose no acknowledged transaction | MG-337, MG-323, MG-347 |
| D-312 | Encrypt optional redacted transcripts with user-scope DPAPI; not portable | S454 | Decryption fails for another Windows user or altered entropy; archives exclude transcripts by default; there is no plaintext fallback | MG-491, MG-355 |
| D-313 | Distinguish local saving from remote retention; no blanket zero-retention promise | S414 | Consent and privacy text name the provider and applicable terms and contain no zero-retention promise; payload review shows exactly what leaves the machine | MG-495, MG-486, MG-487 |
| D-314 | Research yields decisions: 40+ verified sources, at least five primary music co-creation studies, every entry with limits | S326, S327, S328, S329, S330, S331, S332, S456, S457 | The review gate check fails if verified sources, distinct URLs or co-creation studies drop below threshold or any entry lacks limits | MG-316, MG-307 |
| D-315 | Original UI assets and independently implemented patterns; no copied commercial UI, artwork or music; licences reviewed without clearance claims | S364, S320, S325 | Research notes contain the no-copy statement and the register contains no clearance wording; design assets are original files in the repository | MG-306, MG-312 |
| D-401 | One shared project, transport, selection, history and command dispatcher behind five workspaces and two presentation levels | S381, S314, S382, S383 | Switching workspace or presentation level never changes the score, selection or undo history; every command is reachable from the dispatcher | MG-392, MG-393, MG-394, MG-395 |
| D-402 | The global header always shows song/version, durable revision, saved/saving/failed state, provider status and draft vs accepted | S398, S313, S310 | Every state change of the save pipeline is reflected in the header within one UI update; a draft is never labelled accepted | MG-397, MG-400 |
| D-403 | Show actual task counts and states, never invented progress or ETA | S463, S398 | Progress views expose only counts of tasks per real state; no percentage or ETA appears unless computed from completed tasks | MG-400, MG-469 |
| D-404 | Error banners state what is safe, what remains unsaved and what to do | S396, S397, S313 | Every save, provider and recovery error message in the catalogue has the four parts and no blame wording | MG-313, MG-537, MG-350 |
| D-405 | Keep generator catalogue, evaluation, MGL editor, library, extensions and diagnostics reachable through advanced views; hiding docks removes no feature | S381, S315 | The capability map shows every baseline feature reachable from the new shell | MG-309, MG-399 |
| D-406 | Accessible names, keyboard navigation, visible focus, contrast, DPI, reduced motion, theme and colour-blind palettes | S335, S337, S339, S341, S342, S390, S391 | Tab traversal reaches every control without traps; focus is visible; track palette pairs stay distinguishable under simulated colour-vision deficiency | MG-527, MG-528, MG-534, MG-536 |
| D-407 | Layered piano roll: all tracks visible, active track in front, ghosted context, optional explicit multitrack editing | S320, S321, S323, S324, S325 | With N tracks visible only the active track accepts edits by default; turning on multitrack mode is visible and reversible | MG-409, MG-412, MG-413, MG-414 |
| D-408 | Track colour follows stable track IDs; locks, proposals and selection also use patterns, outlines, icons or text | S335, S389, S390 | Reordering tracks does not change their colours; each state remains identifiable in a greyscale render | MG-410, MG-532 |
| D-409 | Hit testing limited to the active track by default; overlap selection and explicit bulk editing | S320, S321, S324 | A click on overlapping notes of two tracks selects only the active track's note; an explicit overlap chooser lists both | MG-413, MG-415 |
| D-410 | Proposal overlays are read-only until an approved patch; before/after compared in synchronized rolls and audio | S310, S326, S327 | Editing gestures on overlay notes are refused; approval applies exactly the previewed patch as one revision | MG-427, MG-498, MG-499 |
| D-411 | One gesture commits one edit; drag state is transient with no database write per mouse event | S313, S324, S376 | A drag with hundreds of mouse events produces exactly one revision and one transaction; view changes create none | MG-421, MG-342 |
| D-412 | Shared scene and interval index, offscreen culling, batched rectangles, cached grid and labels; no per-note widgets | S450, S452 | Paint cost on the stress fixture scales with visible notes, not total notes; widget count is independent of note count | MG-411, MG-430, MG-543 |
| D-413 | Software rendering fully functional including remote desktop; acceleration optional | S465, S452, S451 | With acceleration disabled or software GL forced every piano-roll feature passes its tests; remote-desktop behaviour is recorded as separate manual evidence | MG-549, MG-429 |
| D-414 | The UI thread only paints and handles input; provider and generation work run elsewhere | S366, S402, S463 | While a slow provider or generation job runs, input feedback stays within the 100 ms target | MG-547, MG-545 |
| D-415 | Quantitative design targets (16.7 ms p95 visible rendering, 33 ms fallback, 100 ms input feedback) are targets reported with hardware and variance, not observed facts | S463, S450 | Benchmarks report p95 and variance with the actual host; a missed target is reported, not hidden | MG-542, MG-544, MG-545 |
| D-501 | The workspace service is the single source of truth; music, MGL and orchestration contracts stay Qt-free; storage is a separate adapter | S375, S365, S366 | The core-only build links no Qt or network library; GUI, CLI and MCP read and write through the same service contract | MG-317, MG-322, MG-336 |
| D-502 | One serialized writer per workspace, thread-owned connections, immutable published read models | S366, S376, S360 | Concurrent writers are serialized in submission order and readers never observe a partially applied revision | MG-324, MG-326 |
| D-503 | A project lock makes a second instance read-only | S374, S360 | A second process opening the same workspace gets read-only mode and cannot commit | MG-325 |
| D-504 | An exact revision token over score, AST, constraints, locks and stable IDs plus a sequence number; content-addressed blobs | S370, S371, S372, S373 | Equal canonical content yields equal hashes across runs; an A-B-A change is detected by the sequence | MG-320, MG-321 |
| D-505 | Manual edits, locks, MGL compile, undo, agent patches, merges and approvals share one compare-and-commit path; plans are marked detached instead of silently recompiled | S376, S360 | A stale base revision is rejected on every entry point; a manual edit not representable in the plan marks the plan detached | MG-322, MG-338, MG-366 |
| D-506 | Workspace directory with a database plus a single-file portable archive; MIDI, JSON and WAV are derivatives; library is a rebuildable index | S375, S374 | Deleting the library index and rebuilding it loses nothing; exports never become a second master | MG-317, MG-334, MG-353 |
| D-507 | Schema with constraints, indices, foreign keys, strict typing, quotas and versioned migrations | S362, S377, S361, S369 | foreign_key_check and integrity_check pass after every migration test; a constraint violation aborts the transaction | MG-319, MG-352 |
| D-508 | Store opaque provider profile IDs, never credentials | S458, S405 | A scan of the database, archive and logs finds no key-shaped secret, account e-mail or user-profile path | MG-483, MG-319 |
| D-509 | Commit brief, task, base revision, consent reference, attempt ID and budget reservation before dispatch; a crash around dispatch is uncertain, never assumed unsent | S400, S464 | Killing the process after intent commit and before response marks the attempt uncertain and requires explicit retry | MG-340, MG-341, MG-559 |
| D-510 | Validate the complete response and the musical patch before committing a candidate; raw response optional, musical result mandatory | S464, S400 | Truncated, refused or schema-invalid responses are never committed as candidates and are kept only as safe diagnostics | MG-362, MG-339 |
| D-511 | Approval revalidates against the current revision, locks and dependencies and commits score, plan, graph node, decision and branch head in one transaction | S376, S310 | An approval against a stale revision fails or shows a conflict preview; a crash mid-approval leaves either the old or the new head | MG-338, MG-388, MG-561 |
| D-512 | Gestures commit on completion or after a short debounce; 10-second checkpoints; save failures are sticky and pause paid requests | S396, S398, S459 | With the disk made read-only, the header shows a sticky failure and no new paid request is dispatched | MG-342, MG-343, MG-350 |
| D-513 | WAL, synchronous FULL and foreign keys verified after opening; no hardware-level zero-loss promise; power-cut results reported separately | S360, S361, S362, S459 | The process-kill matrix recovers every acknowledged transaction; documentation contains no hardware-level guarantee | MG-337, MG-351 |
| D-514 | Backups use the online backup API or a consistent snapshot, are verified by hash and integrity check, and are never silently deleted | S363, S361, S368 | A backup taken during writes passes integrity_check and restores to an equal revision hash | MG-347, MG-349 |
| D-515 | Archive import validates paths, symlinks, duplicate names, limits and hashes and always extracts into a new workspace | S369, S371 | Crafted archives with traversal paths, duplicates or hash mismatches are rejected before any file is written | MG-354, MG-567 |
| D-516 | Keep live workspaces on local disks; warn about network shares and sync folders; use the archive for transfer | S374, S459, S368 | Opening a workspace on a network path shows the warning; the archive round-trips between machines | MG-350, MG-572 |
| D-517 | Full DAG of immutable revisions with branches, three-way diff by stable IDs, no automatic merge of conflicts and no history rewriting | S372, S322 | Conflicting edits on two branches produce a conflict preview, never an automatic merge; history is append-only | MG-377, MG-381, MG-384, MG-385 |
| D-518 | Rejected candidates are kept by default; deletion and retention are explicit with a storage quota | S328, S326, S457 | A rejected candidate remains retrievable after restart until explicitly deleted | MG-509, MG-389 |
| D-519 | Transcripts default off; opt-in, redacted, DPAPI-encrypted with TTL and deletion; restoration never needs a transcript | S454 | A workspace with transcripts disabled restores and resumes fully; enabling them writes only ciphertext | MG-491, MG-492 |
| D-520 | Prefer Credential Manager; keep the legacy key file explicitly warned and excluded from workspace and export | S458, S405 | Exports never contain the key file; the legacy option shows a warning each time it is enabled | MG-576, MG-490 |
| D-521 | Hashes cannot replay AI outputs and replay cannot guarantee an equivalent model answer | S403, S406 | Replay results are labelled as new attempts with their own model ID; no test asserts identical model output | MG-390, MG-362 |
| D-522 | Provider retention is separate from local saving; local endpoints may forward data; no blanket privacy guarantee | S414, S461, S419 | Privacy text for each provider kind states where data goes and that provider or local-server settings govern it | MG-495, MG-576 |
| D-523 | Named versions share content; automatic backups are bounded and listed newest first; restore asks for confirmation | S322, S363 | Backup rotation keeps the configured number per branch and never deletes a named version | MG-380, MG-348, MG-386 |
| D-601 | A durable task DAG of roles (plan, foundation, track and section tasks, orchestration, critique, bounded revision, approval) with honest runnable status | S326, S310 | Each of the 20 role profiles is reported as runnable, assigned or skipped; dependencies block dispatch until met | MG-357, MG-358, MG-467 |
| D-602 | Native, Claude or local Qwen selectable per role and per task | S406, S330 | Role and task overrides are persisted and the dispatch records the exact profile and model | MG-484, MG-479 |
| D-603 | Provider handoff reads durable structured musical state, not prior raw conversation | S414, S403 | A task dispatched after restart sends a payload built from the database state; no transcript is required | MG-361, MG-461 |
| D-604 | Context minimization by scope, payload preview, consent, endpoint allowlist, credential redaction and persisted rate, cost and token budgets | S401, S404, S405, S414 | Payload preview equals the bytes sent; requests to non-allowlisted hosts and over-budget requests are refused, also after restart | MG-485, MG-486, MG-487, MG-488 |
| D-605 | All outbound paths use the same factory wrapping transport, consent, privacy, budget, audit and validation | S401, S402 | Every network entry point is constructed by the factory; a static check finds no other network client | MG-482, MG-496 |
| D-606 | No silent remote fallback, background network or account switching; a declined request never picks another remote provider | S310, S400 | Declining consent or a provider error leaves the task paused with explicit choices; no other remote host is contacted | MG-493, MG-462, MG-566 |
| D-607 | Unknown costs are labelled unknown; uncertain outcomes keep a conservative reservation; retries need explicit authorization | S400, S464 | After an uncertain attempt the budget keeps the reservation and the retry button is the only path to a new request | MG-372, MG-485 |
| D-608 | On reopen show pending tasks, provider issues and a Resume action; nothing is sent automatically | S310, S398 | Reopening a workspace with pending tasks performs zero network requests until Resume is chosen | MG-346, MG-370 |
| D-609 | No unrestricted tools or execution of model-generated code; MCP stays local stdio with capability grants and no arbitrary path access | S460 | The MCP bridge opens no socket and rejects tools and paths outside its grants | MG-331 |
| D-610 | Guided, collaborative and autonomous modes; autonomous work stays on a draft branch until the user promotes it; locks always enforced | S310, S327, S328, S330 | In autonomous mode the accepted main branch is unchanged until an explicit promotion; locked notes are never modified | MG-367, MG-368, MG-369 |
| D-611 | Pause or cancel at any time and continue offline or with another provider for unfinished tasks | S310, S463 | Cancel stops new dispatch, keeps completed results and lets unfinished tasks be reassigned | MG-370, MG-371 |
| D-612 | Progress map of tracks by sections, role cards with source provider and model, provenance badges | S398, S330, S463 | Every note change carries a provenance badge; the progress map counts only real task states | MG-468, MG-469, MG-471 |
| D-613 | Findings link to bars; proposed note overlays; A/B audition; accept, reject, revise or accept part of a candidate | S326, S327, S332, S456, S457 | A subset of bars of a candidate can be accepted as one revision; findings navigate to their bars | MG-472, MG-500, MG-505, MG-508 |
| D-614 | Show concise rationale, structured output and tool actions, not purported private reasoning | S310, S464 | Role summaries contain rationale and tool actions only; no field stores or displays hidden reasoning | MG-475, MG-473 |
| D-615 | Symbolic metrics are reported separately from taste and human listening | S331, S332 | Comparison views label metrics as symbolic; no view presents a metric as a listening or quality judgement | MG-502, MG-480 |
| D-616 | Scoped generation with explicit musical constraints and a bounded set of alternatives | S327, S331, S332, S456 | A region request with constraints regenerates only that region and returns at most the configured number of alternatives | MG-453, MG-457 |

## Limitations

- Not a systematic review: sources were chosen to answer the plan's decisions. Search was read-only and limited to
  pages that render as text; several ACM and publisher pages refused automated access.
- Four co-creation studies (S327, S328, S329, S330) are verified at abstract level only; their samples, conditions and
  stated limitations beyond the abstract are not verified and must not be quoted as effect sizes.
- Most HCI sources are heuristics or vendor guidance (S310-S317, S380-S398, S396, S397, S463); they support review
  criteria, not measured usability of MidiGenesis.
- Vendor documentation (Qt, Microsoft, SQLite, Anthropic, LM Studio, DAW manuals) documents intended behaviour of one
  version on one date; living pages (S403, S406, S414, S461, S419, S464) can change without notice.
- S322 (Logic Pro) rests on one browser reading by the lead because automated fetches returned navigation only; it
  covers project alternatives and backups, not note editing.
- The co-creation literature is small-sample, mostly lab or short-session, with many non-expert or novice participants
  and audio-domain tools (S456); generalisation to experienced symbolic composers is uncertain.
- No source justifies the 16.7 ms rendering target specifically; S463 supports 100 ms feedback only. The frame target
  is an engineering choice to be measured (D-415).
- Several automated summaries were produced by a page-reading tool that only read the first 100k characters of long
  pages (S361, S450, S464); unread tails are noted in the entries.

## Contradicting evidence

- Volume of alternatives: S326 reports teams generating large numbers of samples and curating, while S327 reports
  novices overwhelmed by the amount of generated music. Resolution in D-616: bulk generation remains possible but the
  default is a bounded set with scoping and ranking.
- Imperfect output: S457 argues that imperfect, fragmentary outputs encourage active co-creation and ownership, while
  S327 and S331 show users wanting more control and predictability; S457 itself notes the effect may disadvantage
  novices. Resolution: selective acceptance (D-613) plus scoped steering (D-616); no claim about which suits whom.
- GPU acceleration: S450 and S452 present OpenGL painting as accelerated, but S451 documents an extra composition
  step and recommends QOpenGLWindow for speed, S452 says drivers may fall back to software, and S465 shows software GL
  on VMs. Acceleration is therefore not assumed faster (D-309, D-413): it must be benchmarked.
- Durability: S360 and S361 state that WAL with synchronous FULL is durable, while S459 shows durability depends on
  the storage stack honouring flushes (FlushFileBuffers can be disabled on Windows). Resolution in D-513: claim only
  what process-kill and fault-injection tests show; report power-cut separately.
- Privacy of local models: "local" suggests data stays on the machine, but S419 documents serving on the local network
  and S461 says nothing about model-side network access. Resolution in D-522: no blanket privacy guarantee.
- Zero retention: a zero-retention arrangement exists (S414), yet some models require 30-day retention, many features
  are excluded and flagged content may be kept for up to 2 years. Resolution in D-313: no zero-retention promise.
- Control vs simplicity: NN/g progressive disclosure (S381) favours hiding advanced controls, while S331 and S456 show
  musicians wanting many more controls. Resolution in D-401/D-405: two presentation levels with nothing removed.

## Independent review findings

Critical review of the Round 3 entries added by the other research agents (S300-S303, S310-S344, S360-S377,
S380-S398, S400-S406, S410-S419). Severity: high = could support a wrong decision; medium = inflates or misstates evidence;
low = presentation or traceability.

| ID | Sources | Issue | Severity | Resolution |
|---|---|---|---|---|
| R-01 | S313, S380 | Same NN/g article registered twice under two IDs (MG-305 and MG-309), so a raw count overstates distinct evidence | medium | Checker now also counts distinct URLs (96 of 101); both IDs kept because notes cite them; future features should cite S313 |
| R-02 | S335, S388 | WCAG 2.2 registered twice with different verification levels (full text vs official page) | medium | Counted once by URL; S335 is the more complete entry; no rewrite of either |
| R-03 | S343, S395 | Windows contrast-themes page registered twice | low | Counted once by URL; recorded here |
| R-04 | S322 | Was a bibliographic record and could not support any decision; the plan's section-3 row relied on it | high | Two further automated retries in MG-316 failed; the lead read the page in a browser and S322 was upgraded to official page with that provenance stated; D-306 and D-523 now cite it, with D-517 also resting on S372 |
| R-05 | S331 | verified_via presents the 2025 arXiv paper as the IJCAI-23 full text; the arXiv page does not mention IJCAI and its study numbers (18 participants) may differ from the proceedings | medium | Treat numbers as from the arXiv version; claim wording is unchanged because title and authors match; flagged for the MG-307 owner |
| R-06 | S326, S327, S328, S332 | Four of the co-creation studies share authors and one research group, so their agreement is not independent replication | medium | Two independent studies from other groups (S456, S457) added; the co-creation table notes the overlap |
| R-07 | S327, S328, S329, S330 | Abstract-only studies back specific design decisions (for example bounded alternatives); outcomes such as "higher trust" are reported without effect sizes or conditions | medium | Decisions cite them together with a full-text study where possible (D-616 with S331, S332, S456); no effect size is quoted anywhere |
| R-08 | S332 | Composer study participants were largely non-musicians; the decision text applies the result to all composers | low | Limitation already in the entry; D-613 and D-616 do not claim results for experts |
| R-09 | S326 | Register venue says the 21st ISMIR; the Google Research record read on 2026-11-30 says the 20th; the paper was presented at ISMIR 2020 | low | Register value kept (ISMIR 2020); discrepancy recorded, no decision depends on the ordinal |
| R-10 | S339, S393 | S339 is titled for QStyleHints and QAccessibilityHints but its URL is the QAccessibilityHints page; S393 is the QStyleHints page, so the pair overlaps | low | No change needed for decisions; recorded for traceability |
| R-11 | S400, S403, S406 | Provider documentation is used for routing and retry decisions; it says nothing about musical quality and is a living page | low | Decisions using it are limited to protocol behaviour (D-509, D-521, D-602); no quality claim is derived |
| R-12 | AutoCreator section 3, S453 | The plan cites QRhiWidget for Qt 6.8; the class exists since Qt 6.7 | low | The decision (research only under the 6.5 baseline) is unaffected; S453 records the 6.7 origin |
| R-13 | Round 3 notes in docs/lab/engineering/rounds/round3/research | A text search found no wording that presents design intent or automation as user evidence; the evidence-status marker sentence is enforced only for the MG-304..MG-308 notes, and eleven other notes (MG-302, MG-303, MG-309..MG-313, MG-317..MG-321 storage, MG-482..MG-484) do not carry it | low | Recorded for the lead; no other agent's note was rewritten here |
| R-14 | S335, S388, S410 | WCAG 2.2 is now registered three times (MG-308, MG-312, MG-315) | medium | Counted once by URL; future features should cite S335 |
| R-15 | S344, S412 | Accessibility Insights overview registered twice (MG-308, MG-315) | low | Counted once by URL |
| R-16 | S414, S419 | MG-316 had registered the same Anthropic retention and LM Studio settings pages (as S455, S462) in parallel with MG-495 | low | MG-316 withdrew its duplicates before merging and cites S414 and S419; the shared register needs a URL-uniqueness check for new entries |

## Evidence status

No statement in this note is observed MidiGenesis user evidence. The decision map links approved plan decisions to
published sources and to the automated tests that will check them; passing those tests will show the behaviour
exists, not that it is usable or musically good.
