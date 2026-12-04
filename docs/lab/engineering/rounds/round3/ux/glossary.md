# Studio 2.0 glossary and user mental model (MG-310)

Status: design artifact. These are the words the studio will use. Behaviour described for Studio 2.0 is planned,
not built; where today's studio differs, the "Today's labels" table says so. The sample workflows test that the
words are enough to describe the main journeys; they are a consistency check, not evidence that people understand
them (no participant study was run).

Rules: one word per idea, sentence-case labels, plain definitions of at most 40 words. Words listed under Avoid are
never used as labels anywhere in docs/lab/engineering/rounds/round3/ux; the checker `python -I scripts/ux_glossary_check.py` (CTest
`ux.glossary`) enforces this. Basis: users' language and consistency (S380), familiar mental models and clear labels
(S384), alternatives and scoped AI material (S327), making clear what the AI did (S310).

## Terms

### Song

- Label: Song
- Definition: The music you are making, with its tracks, sections, plan, locks and history. It lives in your project folder on this computer and belongs to you, never to a provider.
- Not: A MIDI export or an audio file; those are copies made from the song.
- Avoid: composition, compositions, piece, pieces
- Related: Version, Revision, Branch

### Draft

- Label: Draft
- Definition: Music that is not yet part of the accepted song. Drafts can be listened to, compared and changed, and are never mixed into the accepted song until you accept or promote them.
- Not: An unsaved change; a draft is saved like everything else.
- Avoid: tentative, scratch
- Related: Accepted, Proposal, Branch

### Accepted

- Label: Accepted
- Definition: The state of music you approved as part of the song on its main branch. Autonomous work never changes accepted music without your explicit promotion.
- Not: Final or released; accepted music can still be edited or restored.
- Avoid: final, committed, master
- Related: Draft, Proposal, Branch

### Version

- Label: Version
- Definition: A named point in the song's history that you chose to keep, such as "Verse rewrite". You can open, compare or restore a version at any time.
- Not: Every small edit; small edits are revisions.
- Avoid: snapshot, snapshots, save point
- Related: Revision, Branch, Song

### Branch

- Label: Branch
- Definition: A separate line of work on the same song, for example a draft branch where a role writes a full arrangement while your accepted song stays unchanged.
- Not: A copy of the project folder.
- Avoid: fork, forks
- Related: Draft, Accepted, Version

### Alternative

- Label: Alternative
- Definition: Another option for the same part, kept side by side so you can listen and pick one. Picking one does not delete the others.
- Not: A version of the whole song.
- Avoid: variation, variations, take, takes
- Related: Candidate, Proposal

### Proposal

- Label: Proposal
- Definition: A change offered for your review, showing exactly which tracks and bars it touches. You compare it with the song, then accept, reject or revise it.
- Not: A change already applied; nothing changes until you accept.
- Avoid: suggestion, suggestions, suggest, suggests, patch, patches, diff
- Related: Candidate, Draft, Accepted, Revision

### Candidate

- Label: Candidate
- Definition: A checked musical result produced by a task and kept in the song's history, whether or not it is ever offered as a proposal.
- Not: Raw text from a provider; only results that pass musical checks become candidates.
- Avoid: attempt, attempts
- Related: Task, Proposal, Alternative

### Role

- Label: Role
- Definition: A musical responsibility inside a session, such as Bass writer or Harmony planner, with its own instructions, scope and provider choice. Studio 2.0 has 20 roles.
- Not: A person, a separate conversation or a remote account.
- Avoid: agent, agents, bot, bots, assistant
- Related: Task, Provider, Session

### Provider

- Label: Provider
- Definition: Who does the work for a role: the built-in offline algorithms, Claude through the official service, or a local model on this computer. Nothing is sent to a provider without your consent; a local model may still forward data elsewhere.
- Not: An account or a subscription; providers are chosen per role.
- Avoid: AI service, vendor, LLM
- Related: Role, Session, Task

### Session

- Label: Session
- Definition: One run of composing work from a brief, in guided, collaborative or autonomous mode, made of tasks for roles. It can be paused, resumed after reopening, or cancelled.
- Not: A chat history; the session keeps musical results, not conversations.
- Avoid: chat, chats, conversation, conversations
- Related: Task, Role, Provider, Branch

### Task

- Label: Task
- Definition: One unit of work for one role, such as writing the bass for the chorus. Its status is one of queued, running, waiting for review, approved, failed, interrupted or uncertain.
- Not: A progress percentage; the studio shows real task counts only.
- Avoid: job, jobs
- Related: Role, Candidate, Session, Uncertain

### Revision

- Label: Revision
- Definition: One saved state of the song after a change, such as an edit, an accepted proposal or an undo. The header shows the latest saved revision.
- Not: A named version; revisions are automatic, versions are chosen by you.
- Avoid: commit, commits, checkpoint
- Related: Version, Saved, Song

### Saved

- Label: Saved
- Definition: Your latest change is safely on disk in the project folder and will be there after a restart.
- Not: Saving; the label appears only after the save has finished.
- Avoid: synced, stored, persisted
- Related: Saving, Not saved, Save failed, Revision

### Saving

- Label: Saving
- Definition: The studio is writing your latest change to disk right now. Do not assume it is safe until the label changes to Saved.
- Not: Saved.
- Avoid: syncing, autosaving
- Related: Saved, Save failed

### Not saved

- Label: Not saved
- Definition: There are changes that are not yet on disk, for example a note drag still in progress or a change made while saving was paused.
- Not: Save failed; nothing has gone wrong yet.
- Avoid: dirty, modified
- Related: Saved, Saving, Save failed

### Save failed

- Label: Save failed
- Definition: The studio could not write your change to disk. The change is kept in memory, paid requests are paused, and the message says what is safe and what to do.
- Not: Lost work; the studio keeps the change and tells you how to keep it.
- Avoid: sync error, write error
- Related: Not saved, Saved, Uncertain

### Lock

- Label: Lock
- Definition: A protection you put on a track, chord or note so that no edit, task or proposal can change it until you unlock it.
- Not: Mute or hide; locked music still plays and shows.
- Avoid: freeze, frozen
- Related: Proposal, Task

### Uncertain

- Label: Uncertain
- Definition: The studio cannot tell whether a request reached the provider, for example after a crash during sending. It will not resend by itself; you choose to retry or discard.
- Not: Failed; the request may have been processed and may have cost money.
- Avoid: lost, maybe sent
- Related: Task, Provider, Save failed

## Relationships

A Song has one or more Branches. The accepted song is on the main Branch; Draft work happens on other Branches. Every
change makes a new Revision; a Version is a Revision you named. A Session runs Tasks for Roles, and each Role uses
the Provider you chose for it. A Task produces Candidates; a Candidate offered for your review is a Proposal, and
Candidates for the same part are kept as Alternatives. Accepting a Proposal makes it Accepted and creates a new
Revision. The save state of the latest change is shown as Saved, Saving, Not saved or Save failed.

## Today's labels

Labels in today's studio and the Studio 2.0 label that replaces them (verify against the MG-302 inventory when
merged; source checked at the Round 3 baseline).

| Today's label | Studio 2.0 label | Why |
|---|---|---|
| Composer session | Session | One word per idea; the panel shows the session |
| Composer workbench | Proposal review (Proposal) | The panel's job is reviewing proposals |
| Variations, Make variations | Alternatives, Make alternative | Alternative is the glossary word |
| Jobs | Tasks (Task) | Task is the glossary word |
| Models | Providers and models (Provider) | Name the concept users choose |
| Provider studio | Provider settings (Provider) | Settings for providers, consent and budgets |
| Library | Song library (Song) | Lists songs |
| MGL plan | Plan (unchanged) | Plan text stays; MGL named in the editor title |
| Generators | Generators (unchanged) | Strategy catalog for experienced users |
| Quality | Quality (unchanged) | Symbolic metrics, not taste |
| Window title marker " *" | Not saved | Text instead of a symbol |
| Status bar "Ready. Offline algorithmic engine; no network used." | Offline (Provider) | Header provider status |
| Recover: "A recovery journal was found..." | Recovery (Revision, Song) | Recovery browser in History, MG-311/MG-313 copy |
| Approve / Reject (session and workbench) | Accept / Reject (Accepted) | The result state is Accepted |

## Sample workflows

#### Workflow 1: First song (newcomer)

Persona: newcomer, offline, no provider set up.

1. Choose Create song, describe the mood and length, and keep the offline **Provider**.
2. The studio starts a guided **Session**; the header shows **Task** counts such as 3 queued, 1 running.
3. When a **Proposal** is ready, listen, compare it with the empty **Song** and accept it.
4. The header shows Saving, then **Saved**, with the new **Revision** number.

#### Workflow 2: Revise the chorus (experienced)

Persona: experienced user in the Professional level.

1. Put a **Lock** on the melody track.
2. Select bars 17 to 24 and ask the Harmony planner **Role** for a new chorus harmony.
3. Review the **Proposal**: it lists the touched bars and tracks and respects the lock.
4. Choose revise, adjust the chords, then accept; the music becomes **Accepted** and a new **Revision** appears.

#### Workflow 3: Compare alternatives

Persona: newcomer.

1. Ask for three **Alternatives** for the bass line in the verse.
2. Each **Candidate** is listed by number; listen to each one against the **Song**.
3. Keep alternative 2 as a **Proposal** and accept it; the other two stay in the history.

#### Workflow 4: Recover after a crash

Persona: any user; the computer restarted during work.

1. On reopening, the studio shows the last **Saved** **Revision** and lists one **Task** as interrupted and one as **Uncertain**.
2. Nothing is sent automatically. Open the uncertain task, read that the request may have reached the **Provider**, and choose retry or discard.
3. Name the current state as a **Version** before continuing.

#### Workflow 5: Work offline

Persona: experienced user without network access.

1. In Provider settings every **Role** uses the offline **Provider**; the header says Offline.
2. Start an autonomous **Session** on a new **Branch**; the accepted song does not change.
3. Review the **Draft** branch, then promote two sections and leave the rest as a **Draft**.

#### Workflow 6: Claude for one role, a local model for another

Persona: experienced user who has set up both providers.

1. Assign Claude as the **Provider** for the Melody writer **Role** and a local model for the Drum pattern role.
2. Before the first request the consent dialog shows what will be sent; allow it for this **Session** only.
3. A save problem occurs; the header shows **Save failed** and paid requests pause. Fix the disk problem and the header returns to **Saved**.
4. Each **Task** card shows which provider produced its **Candidate**.
