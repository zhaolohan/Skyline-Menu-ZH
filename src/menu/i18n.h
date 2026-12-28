#pragma once
// Simplified Chinese translation of the menu text. The menu keeps English labels, ids and keys internally; only the
// strings that are drawn (menu::Text / menu::Measure) go through Tr().
#include <string>

namespace menu::i18n {

void SetChinese(bool on);  // any thread
bool IsChinese();          // any thread
// Render thread. Returns a static literal for known strings, or a short-lived thread-local buffer for composed text.
const char* Tr(const char* s);

}  // namespace menu::i18n
