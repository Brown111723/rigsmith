#pragma once

namespace rig
{
/** Set on a thread that makes instruments nobody will see (the dice trying things): they aren't on the family's list, and run no timers. */
inline thread_local bool backstage = false;
}
