# Contract: a line over the bound at the parent

| Arrives | Answer | After it |
|---|---|---|
| up to 1,048,576 bytes and a line end | as before | the bridge goes on |
| more, with its line end | one line: `{"ok":false,"code":"bridge.protocol",...}` "line too long" | everything is dropped; the connection ends within 1.5 seconds of serving |
| more, without a line end yet | the same, one line in all | the same; the rest of the line gets no answer |

`poll` returns false and `connected` is false after the end. The bridge process ends with exit code 3 at its next call (MG-1210).
