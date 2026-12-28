#pragma once
// Screen filters: removes the game's timecycle screen effects (colour filter, vignette, film grain, lens effects and
// heat haze) by holding their timecycle values at neutral every frame, after the game updates them.
#include <atomic>
#include <string>

namespace features {

inline std::atomic<bool> g_nfColour{false}, g_nfVignette{false}, g_nfGrain{false}, g_nfLens{false}, g_nfHaze{false};
inline std::atomic<int> g_nfTempStrength{30}, g_nfTintStrength{30};  // 0..100%, removal amount
inline std::atomic<bool> g_nfCompare{false};  // temporarily show the game's own filters (not saved)
inline std::string g_nfWhy = "not located yet";

void LocateNoFilter();    // once at start: locates the timecycle update and hooks it
void ShutdownNoFilter();  // takes our handler away

}  // namespace features
