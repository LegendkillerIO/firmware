#ifndef GEO_RUNNER_H
#define GEO_RUNNER_H

// Original Geometry-Dash-style endless runner (own game, not RobTop's assets/levels --
// those are copyrighted; this is just the "jump the square over spikes" mechanic).
// One button: Sel = jump, Esc = quit. Built the same way Bruce's existing "Megalodon"
// easter egg is (tft draw calls + bruceConfig colors), so it also works fine on a
// monochrome SH1106 panel.
void geoRunner_setup();

#endif
