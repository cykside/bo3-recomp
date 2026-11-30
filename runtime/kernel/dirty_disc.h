#pragma once
// A disc that cannot be read to the end ("dirty disc"), as the launcher is told
// of it: the run's log carries the line `the title reported a dirty disc`
// (android/.../DirtyDisc.kt reads it when the player is back on the launcher).
//
// A title that finds a file unreadable does one of two things. Most ask the
// console for its error screen (XamShowDirtyDiscErrorUI), and quit. Call of
// Duty 4's engine does not: it fails with Com_Error ("Could not find zone"),
// leaves the message as launch data and starts its own executable again, which
// the app takes for the title's other one and starts as a new run, and that run
// is the newest in the log, without a word about the disc.
//
// The disc image is what knows the difference between a file that is not on
// the disc and one the copy was cut short of: its directory names it, and its
// data is past the image's end. A title that asks for one and then ends on an
// error is told of here.
#include <string>

namespace kernel::dirtydisc
{
    // The title asked for the console's error screen.
    void TitleAsked();
    // The title opened a file the image was cut short of (once per name is enough).
    void NoteCutOff(const std::string& name);
    // The title starts an executable. `leftError` is whether it left an error
    // message as launch data. True when this is the end of a run that could not
    // read its disc, now said in the log: the title is not to be started again.
    bool OnRestart(bool leftError);
    // Back to a run that has read nothing wrongly (the tests).
    void Reset();
}
