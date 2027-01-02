# Research: The consent for the Claude API names the account and ends with it (MG-4337)

Read on 2026-12-23 at base 02ccc5a8ff. Nothing was run; the fault is "read, not reproduced". Task T001 reproduces it first.

## 1. Where the fixed name goes

`Options::keyLabel` is "studio" (`src/gui/ai_connection.cpp:1178`). It goes into: the question (`src/ai/api_verb_route.cpp:109`), the consent file
(`:190`), the fingerprint of the question (`:65`), each call record (`:307`), the price stamp (`:290`), the head of the tab and the records of rights
(`src/gui/api_verb_transport.cpp:22`).

- **Decision**: `keyLabel` stays "studio" everywhere it is stored. The question gets the account's name from a second value that is never stored. The
  fingerprint of the question goes on using "studio", so MG-4437 sees no changed text.
- **Alternative considered**: put the e-mail address into `keyLabel`. Then it would stand in call records, and a fingerprint without a random part
  would let anyone test a guessed address.

## 2. Recognising the account

- **Decision**: a random salt per consent, and the SHA-256 of salt, name and key. Both the name and the key have to fit.
- **Rationale**: a key has at least 20 random characters, so it can't be guessed from the sum. The name is hidden by the key in the same sum. A new
  salt per consent keeps two songs from showing that they use the same account.
- **Alternatives considered**: the masked key ("...WXYZ"), which shows a part of the key (FR-006) and can be equal for two keys; the name alone, which
  does not notice **Replace key**; a counter that rises with each change, which misses a key file edited outside the program.

## 3. The key that is compared is the key that goes

The studio reads the key anew for each send (`ModelManager::chosenAccountKey`, `src/gui/panels.cpp:1348`), after the consent was checked. An account
switched in between would pay without a question.

- **Decision**: the route reads the account once for a send, compares it, and the key source of this connection hands out a key only when it is the
  compared one. Otherwise the adapter gets none, and the route answers `route.api.account_changed`.
- The connection for the AI verbs has its own chain (`verbChain_`). The other ways are in section 7.

## 4. No change to another account by itself on this way

The change after a rejected key (`AccountFailoverProvider`) is built in for the status check and the generate job (`src/gui/provider_studio.cpp:1316`,
`src/gui/mainwindow.cpp:2243`), not for the studio's AI connection. With the decision of section 3 a later built-in change would be refused here, not
paid silently.

## 5. Kept session

The verbs session is kept when the account changes (`buildVerbApiRoute`). That is right: limits and counts go on (FR-009). The account is asked at
each send, not once per session.

## 6. The question's place

`ApiRouteVerbTransport::send` asks `consentCovers` before the question and again inside the route's `send`. A change while the question is open is
therefore seen by the second check.

## 7. The general consent (default until the owner answers)

The key of this consent is provider, address and model (`consentKey`, `include/midigenesis/qt/consent.h`; `findProvider` in the shared store). The
text is made in `describeConsentRequest` (`src/qt/consent.cpp:34`), the two choices in `src/gui/consentdialog.cpp:31-34`.

- **Decision**: the account goes into the request for consent beside the key, and the grant gets the two fields of section 2. The version number of
  the text isn't raised: a grant without an account doesn't count for a real key anyway, and a higher number would ask for other servers too, whose
  text doesn't change.
- **Alternatives considered**: the account as a part of the key: its name would then stand in the stored file.
- The change to another account after a rejected key (section 4) asks the same rule before it takes the next one (`src/ai/keys/keyfile.cpp:382`).
- `src/qt/claude_connect_service.cpp:150` stores a grant without this question; it gets the account that was just connected.
