A skin for Lyserginum: how to draw it
=====================================

The window is one still picture of the instrument (panel.png) with the moving parts laid over it by the
program: knobs it turns, levers it moves, buttons and keys it presses, lamps it lights. guide.png shows where
every part stands and its name; skin.xml lists the same parts with their places.

1. panel.png - the whole instrument seen straight from above, with no perspective, in any light you like
   (a photograph of the unit in a darkened room, for one). Leave out everything that moves: no knobs, no
   lever handles, no buttons, no keys, lamps unlit. Lettering, screws, shadows of the case stay in.
   Keep the proportions of the template (width : height as in skin.xml) or change width and height there.
   Any pixel size will do: a picture is stretched onto its place.
2. The parts, each on a transparent ground, lit as they would be in that scene:
   knob.png, knob_big.png - a knob POINTING STRAIGHT UP; the program turns it. If the light on it must
     not turn with it, draw a strip of frames instead, top to bottom, from the knob's left end to its
     right end, and write frames="64" (or how many) in its line of skin.xml.
   lever2.png - a strip of two frames, top to bottom, the lower position first.
   button_up.png / button_down.png, key_white_up / _down, key_black_up / _down - not pressed and pressed.
     The program writes a button's name over the common picture; a part given pictures of its own
     (up=".." down=".." in its <part> line) is left as drawn.
   lamp_off.png / lamp_on.png - the lit one may carry its glow: make the lamp's w and h larger for it.
   step_off.png / step_on.png / step_run.png - a step: plain, chosen, sounding. The program writes its number.
3. Every part can be moved, resized, given pictures of its own or hidden: its <part> line in skin.xml takes
   x and y (the centre), w and h, sweep (a knob's turn in degrees), image / frames, up / down, off / on / run,
   hidden="1". So the picture decides where things are: draw first, then set the places to match it.
4. <display ground="#.." ink="#.."/> sets the colours of the display and of the LENGTH window.

Put the folder into Documents\Lyserginum\Skins and choose it in the display's menu (Skin). While it is on, the
window reads the folder again whenever a file in it changes: save a picture and see it.
