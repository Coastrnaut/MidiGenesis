# Contract: percussion part in score.musicxml

- part-list: `<score-part id="Pn"><part-name>NAME</part-name>` then per key `<score-instrument id="Pn-Ik"><instrument-name>GM
  NAME</instrument-name></score-instrument>`, then per key `<midi-instrument id="Pn-Ik"><midi-channel>c</midi-channel>
  <midi-program>p</midi-program><midi-unpitched>k+1</midi-unpitched></midi-instrument>`.
- measure 1 attributes: divisions, time, `<clef><sign>percussion</sign></clef>`; no `<key>`.
- note: `[<chord/>]<unpitched><display-step>S</display-step><display-octave>O</display-octave></unpitched><duration>`
  `[ties]<instrument id="Pn-Ik"/><voice>v</voice><type>...`[`<notehead>x</notehead>`].
