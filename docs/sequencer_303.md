# The instrument's sequencer: what every switch does

Written from the owner's manual of April 1982 (the scan at archive.org, "synthmanual-roland-tb-303-owners-manual"),
in our own words, as the specification for `src/seq`. Page numbers are the manual's.

## The panel

Middle row, left to right: TEMPO, the TRACK / PATT. GROUP selector, the MODE selector, VOLUME.

- **TRACK / PATT. GROUP**: seven positions. Tracks 1 and 2 use pattern group I, 3 and 4 group II, 5 and 6 group III,
  7 group IV. In the pattern modes only the group counts.
- **MODE**: TRACK WRITE, TRACK PLAY, PATTERN PLAY, PATTERN WRITE. Not to be turned while running.

Bottom block, left to right:

| Switch | Lettering | Lamp |
|---|---|---|
| CLEAR | `D.C.` / `BAR RESET` above, `PATTERN CLEAR` below | - |
| RUN/STOP | `RUN` | RUN (battery) |
| PITCH MODE | | PITCH MODE |
| FUNCTION | `BAR` below | NORMAL MODE |
| keys C C# D D# E F F# G G# A A# B C | white keys: `PATTERN 1 ... 8`; C#: `DEL`; D#: `INS` | one over each |
| TIME MODE | | TIME MODE |
| DOWN | time sign "note"; below `STEP`, `9` | one |
| UP | time sign "tie"; below the triplet sign, `0` | one |
| ACCENT | time sign "rest"; below `A`, `100` | one |
| SLIDE | below `B`, `200` | one |
| BACK | the segno sign above | - |
| WRITE/NEXT | `D.S.` above, `TAP` below | - |

DOWN and UP together are lettered TRANSPOSE; A and B are PATT. SECTION. The keys 1 ... 8, DOWN, UP, ACCENT, SLIDE are
the "selector switches".

## The memory

- 64 patterns: 4 groups x sections A, B x 8. A pattern holds, apart from one another: the pitches in the order they
  are played (each with transpose down or up, accent, slide), the time (for every step: a note begins, the note
  before goes on, rest), the step mode (a beat is 4 steps, or 3 steps for triplets) and the step number (1 ... 16;
  1 ... 15 with triplets). A step that begins a note takes the next pitch of the list.
- 7 tracks of 64 measures. A measure holds a pattern of the track's group (section and number) and a shift (a key of
  the keyboard, C for none). A piece longer than 64 measures runs on into the following tracks (256 at most, and no
  further than track 7); it is then one track, with one D.C. The D.C. measure is the last one; a track also has one
  segno measure.

## PATTERN WRITE

1. Choosing: the group with the selector, the section with A or B, the pattern with a key 1 ... 8 (NORMAL MODE). The
   pattern's lamp flashes, the section's is lit.
2. Clearing: hold the pattern's key and press PATTERN CLEAR. The time is cleared (all rests), the step mode is 4 to
   a beat, the step number 16 (p. 11, 53, 54).
3. Step mode: FUNCTION held, UP (the triplet sign): 3 steps to a beat, the step number becomes 12. There is no way
   back but clearing (p. 54, 63).
4. Step number: FUNCTION held, DOWN (STEP) pressed once for every step. Pressing FUNCTION again starts the count
   anew (p. 56).
5. PITCH MODE: its lamp lights, the place is the first pitch. A key writes the pitch at the place, sounds it and
   moves on; DOWN or UP held with the key writes it an octave down or up. BACK goes one place back. Writing a pitch
   clears its accent and slide. FUNCTION ends (NORMAL MODE) (p. 12, 13, 19, 20, 44).
6. Hearing the pitches and writing ACCENT and SLIDE: PITCH MODE, then TAP for every pitch (it sounds while held, its
   key's lamp and the lamps of DOWN, UP, ACCENT, SLIDE show it). With TAP held, ACCENT or SLIDE turns that pitch's
   accent or slide on or off. FUNCTION ends (p. 13, 40-44).
7. TIME MODE: its lamp lights, the place is step 1. DOWN writes "a note begins", UP "goes on", ACCENT "rest", each
   moving one step on; after the step number's worth of presses the instrument is in NORMAL MODE by itself. No sound.
   TAP in TIME MODE steps through what is written (the three lamps show it) and ends the same way. A "goes on" at
   the very beginning is written as "a note begins" (p. 14-16, 63).
8. The time by tapping: PATTERN WRITE, running; CLEAR pressed while running clears the time (the pitches stay) and a
   metronome ticks (every eighth, every quarter with triplets, the first one lower). TAP in time writes "a note
   begins" at the step it falls on; with a key 1 ... 8 held (sustain) every step up to the next tap "goes on" and
   there are no rests; without it the note lasts while TAP is held. When the measure is full the pattern plays
   (p. 36, 37, 63).
9. RUN/STOP plays the chosen pattern over and over.
10. A slide on the last pitch reaches the first note of whatever is played next; a slide between two equal pitches is
    a tie; a slide into a rest does nothing (p. 44, 63).

## PATTERN PLAY

- The pattern is chosen as in PATTERN WRITE. While running, a newly chosen pattern or section begins with the next
  measure; the group cannot be changed while running (p. 48).
- Chain: two keys of one block (1 ... 4 or 5 ... 8) pressed together play every pattern from the lower to the higher
  one after another, round and round. Keys of different blocks: only the last pressed counts. A change waits for the
  chain's end (p. 59-61).
- Shift: PITCH MODE held and a key: the pattern (the whole chain) is played in that key from the next measure, C
  being no shift. Choosing another pattern removes the shift (p. 48, 59).
- Tuning aid, stopped: PITCH MODE held and a key, then TAP sounds that pitch (p. 33).

## TRACK WRITE

1. The selector chooses the track (and by it the group). BAR RESET (stopped) puts the track at measure 1.
2. RUN/STOP: the pattern of the measure plays over and over (what was written there before).
3. Choose a pattern (section, key, also a chain, also a shift with PITCH MODE held): it is now what plays.
4. WRITE/NEXT writes it into the measure and goes to the next measure (a chain writes one measure for every pattern).
   Pressed without choosing anything, it only goes on (checking).
5. The last measure: choose, press D.C., then WRITE/NEXT.
6. PITCH MODE held shows the measure's shift on the keys' lamps.
7. BACK (the segno sign), running: the sign is put on the measure that plays.
8. BAR (FUNCTION) held, stopped, then the measure number on the selector switches (100, 200, then the tens, then the
   ones; 9 is DOWN, 0 is UP): the track stands at that measure (p. 69, 70).
9. FUNCTION held and DEL (C#), after naming a measure: it is taken out and the rest move up; D.C. moves with them.
   FUNCTION held and INS (D#): then RUN/STOP, choose, WRITE/NEXT, RUN/STOP: a measure is put in before the named one
   (p. 71-73).
10. BAR held shows the measure number on the lamps, also while running; BAR held with D.C. shows the D.C. measure,
    with BACK the segno measure (p. 73).

## TRACK PLAY

- The selector chooses the track, BAR RESET puts it at measure 1 (or BAR and a number names another), RUN/STOP plays
  from there to the D.C. measure and again from measure 1.
- D.S. (the TAP button) while playing: when the measure is over the track goes on from the segno measure.
- Turning the selector while playing: the track is played to its D.C. measure, then the other begins.
