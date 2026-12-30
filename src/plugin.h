// SPOONER-VI as an adapter runs it: two script fibers, a key handler and an end. How they get called is the adapter's.
#pragma once
#include <windows.h>

namespace sv::plugin {

void attach(HMODULE self);  // the plugin's own file, to find its folder
void menuFiber();
void jobFiber();
void key(DWORD vk, bool up, bool wasDown);  // any thread the host calls it on
void unload();                              // must not wait
void detach();

}  // namespace sv::plugin
