#ifndef PROJECTOR_B_GONE_H
#define PROJECTOR_B_GONE_H

// Projector-B-Gone: loops through every command in a Flipper-format .ir file and
// fires them one after another, exactly like "Spam all" in Custom IR, but reachable
// as its own menu entry so it behaves like TV-B-Gone's one-button workflow.
//
// Bruce has no built-in database of projector power codes (unlike TV-B-Gone, which
// ships Mitch Altman's long-standing TV code database) -- projector remotes are far
// less standardised and there is no reliable public hex dump covering them. So this
// reads the codes from a file you supply instead of baking in guessed/unverified data:
//   /BruceIR/projectors.ir   (SD card)   or   /projectors.ir   (LittleFS)
//
// Fill that file with:
//   - codes you capture yourself from your own remote(s) with Bruce's IR Read, or
//   - a community "Projectors" pack in Flipper IR format (many exist on GitHub IR
//     databases such as flipper-irdb) copied onto the SD card.
// Each line in a Flipper .ir file is one named command; this just replays all of them.
void StartProjectorBGone();

#endif
