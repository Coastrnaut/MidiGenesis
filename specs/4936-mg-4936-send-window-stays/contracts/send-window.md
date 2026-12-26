# Contract: the send window

1. While a send runs, Escape and the close button change nothing but the status line: "Claude Code is still working. Press Stop to stop
   it." After Stop the line says "Stopping the request. Nothing is sent again."
2. Stop before the call is counted: code `cli.stopped`, no start, no call number, no record of a call.
3. Stop after that: the call ends as cancelled, with its number. Claude Code isn't given the text if it hasn't got it yet.
4. A window destroyed during a send ends the send and hands on its outcome with the call number.
5. Closing the studio during a send asks "The AI is still working": "Keep the window open" (preset, Escape) or "Stop the request and
   close". The studio then closes when the send has ended, unless an answer arrived.
