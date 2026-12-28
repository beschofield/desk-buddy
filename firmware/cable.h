// What the buddy says to a computer over its USB cable, so that the choosing page (site/) can
// change who is awake and what they are called.
//
// Both sides send lines of words with a tab between them. The buddy's lines start with @,
// because its log messages come down the same cable.
//
//   Computer                          Buddy
//   hello                             @buddies 1, then one @buddy line for each, @showing, @ready
//   awake  Frog  Chick  ...           @ok   everyone awake, in swiping order
//   names  Frog  Kevin  ...           @ok   every name chosen on the page, in pairs
//   show   Frog                       @ok   brings Frog on screen
//                                     @no   and the reason, if it couldn't
//                                     @showing  Frog   whenever the buddy on screen changes
//
// @buddy  Frog  Kevin  Frog  5  5     its permanent name, its name now, its name if the page's is
//                                     cleared, then its place in the swiping order now and in
//                                     lineup.h, where -1 is resting
#pragma once

namespace cable {
enum Asked { NOTHING, HELLO, LINEUP, SHOW };
Asked listen(int current, int& which);  // reads at most one line. Which is only set for SHOW
void showing(int which);
}
