# Quickstart: MG-4045

Build `mg_studio_tests` (preset `agent-ninja-release`), then:

```text
ctest --preset agent-ninja-release -R "^test_composer_session"
```

The AI is a scripted stand-in; nothing is sent.

By hand: compile a plan, lock its first track, press "Start from brief" on the session page. The message names the plan and a button with its title
appears. Press it: the session starts, and the track stays locked.

Planted faults, taken back afterwards:

1. No offer is made: `refusedBriefOffersTheOpenPlan` fails.
2. The names of the tracks are not compared, or a plan that does not compile over the song is offered: `noOfferWithoutThePlanOfTheSong` fails.
3. The offered plan is started without the button: `refusedBriefOffersTheOpenPlan` fails on the number of requests and questions.

The results go to `C:/GIT/MidiGenesis-tmp/spec-texts-logs/locks-20261222/results/MG-4045-results.md`.
