// Simplified Chinese lookup for the menu text: exact dictionary (zh_table.inc), ASCII-case-insensitive fallback
// (the menu upper-cases page paths and dividers), then rules for the composed texts (counts, notifications).
// Kept free of <regex> and of newer glibc symbols so the mod loads on glibc 2.38.
#include "menu/i18n.h"

#include <atomic>
#include <cstddef>
#include <string>
#include <string_view>
#include <unordered_map>

namespace menu::i18n {
namespace {

std::atomic<bool> g_zh{true};

struct Entry {
    const char* en;
    const char* zh;
};
constexpr Entry kEntries[] = {
#include "zh_table.inc"
};
constexpr size_t kEntryCount = sizeof(kEntries) / sizeof(kEntries[0]);

char AsciiLowerChar(char c) {
    return (c >= 'A' && c <= 'Z') ? char(c - 'A' + 'a') : c;
}

std::string AsciiLower(std::string_view s) {
    std::string out(s);
    for (char& c : out)
        c = AsciiLowerChar(c);
    return out;
}

bool StartsWith(std::string_view s, std::string_view p) {
    return s.size() >= p.size() && s.compare(0, p.size(), p) == 0;
}
// ASCII case-insensitive prefix check: DrawToasts capitalises the first letter of a toast body.
bool StartsWithI(std::string_view s, std::string_view p) {
    if (s.size() < p.size())
        return false;
    for (size_t i = 0; i < p.size(); ++i)
        if (AsciiLowerChar(s[i]) != AsciiLowerChar(p[i]))
            return false;
    return true;
}
bool EndsWith(std::string_view s, std::string_view p) {
    return s.size() >= p.size() && s.compare(s.size() - p.size(), p.size(), p) == 0;
}
bool AllDigits(std::string_view s) {
    if (s.empty())
        return false;
    for (char c : s)
        if (c < '0' || c > '9')
            return false;
    return true;
}
std::string ReplaceAll(std::string s, std::string_view from, std::string_view to) {
    for (size_t p = 0; (p = s.find(from, p)) != std::string::npos; p += to.size())
        s.replace(p, from.size(), to);
    return s;
}

const std::unordered_map<std::string_view, const char*>& ExactMap() {
    static const auto* m = [] {
        auto* p = new std::unordered_map<std::string_view, const char*>();
        p->reserve(kEntryCount * 2 + 8);
        for (const Entry& e : kEntries)
            p->emplace(std::string_view(e.en), e.zh);
        return p;
    }();
    return *m;
}
const std::unordered_map<std::string, const char*>& LowerMap() {
    static const auto* m = [] {
        auto* p = new std::unordered_map<std::string, const char*>();
        p->reserve(kEntryCount * 2 + 8);
        for (const Entry& e : kEntries)
            p->emplace(AsciiLower(e.en), e.zh);
        return p;
    }();
    return *m;
}
const char* LookupExact(std::string_view v) {
    const auto& m = ExactMap();
    auto it = m.find(v);
    return it == m.end() ? nullptr : it->second;
}
const char* LookupLower(std::string_view v) {
    const std::string low = AsciiLower(v);
    const auto& m = LowerMap();
    auto it = m.find(low);
    return it == m.end() ? nullptr : it->second;
}
const char* Lookup(std::string_view v) {
    if (const char* t = LookupExact(v))
        return t;
    return LookupLower(v);
}

const char* Save(std::string s) {
    static thread_local std::string ring[64];
    static thread_local unsigned next = 0;
    std::string& slot = ring[next++ & 63u];
    slot = std::move(s);
    return slot.c_str();
}

std::string TrStr(std::string_view s);

std::string WhoCn(std::string_view who) {
    if (const char* t = Lookup(who))
        return t;
    return std::string(who);
}

std::string TrMods(std::string_view m) {
    static constexpr std::string_view kAnd = " and ", kMore = " more";
    if (EndsWith(m, kMore)) {
        const size_t p = m.rfind(kAnd);
        if (p != std::string_view::npos) {
            const std::string_view num = m.substr(p + kAnd.size(), m.size() - p - kAnd.size() - kMore.size());
            if (AllDigits(num)) {
                std::string out = TrStr(m.substr(0, p));
                out += "，另有 ";
                out += num;
                out += " 个";
                return out;
            }
        }
    }
    return TrStr(m);
}

bool Pattern(std::string_view s, std::string& out) {
    static constexpr std::string_view kUnavail = "Unavailable: ";
    static constexpr std::string_view kUnavailSp = " Unavailable: ";
    static constexpr std::string_view kMissing = "Missing ";
    static constexpr std::string_view kOption = "Option ";
    static constexpr std::string_view kWanted = "Wanted level ";
    static constexpr std::string_view kPlace = "Place ";
    static constexpr std::string_view kNoFiles = "No files in ";
    static constexpr std::string_view kBankUnavail = "Bank unavailable: ";
    static constexpr std::string_view kGarageUnavail = "Not saved to your garage: ";
    static constexpr std::string_view kVehUnreadable = "vehicle list unreadable: ";
    static constexpr std::string_view kNoVehList = "no vehicle list at ";
    static constexpr std::string_view kMoneyUnavail1 = "Money is unavailable: ";
    static constexpr std::string_view kMoneyUnavail2 = "money unavailable: ";
    static constexpr std::string_view kRefusedStatus = "the game refused it (status ";
    static constexpr std::string_view kStatus = "status ";
    static constexpr std::string_view kStrength = "strength ";
    static constexpr std::string_view kPiecesRefused = " pieces refused)";
    static constexpr std::string_view kNothingOn = "nothing went on (";
    static constexpr std::string_view kOn = "on (";
    static constexpr std::string_view kFootHead = "Q / E TABS   ENTER SELECT   BACK RETURN   ";
    static constexpr std::string_view kFootTail = " HOTKEY";
    static constexpr std::string_view kPressFor = "Press a key or buttons for ";
    static constexpr std::string_view kPressAdd = "Press ", kAddTail = " or Y on an option to add one";
    static constexpr std::string_view kKeep = "Keep ";
    static constexpr std::string_view kOpenWith = "Skyline opens with ";
    static constexpr std::string_view kNeeded = " is needed elsewhere";
    static constexpr std::string_view kOpens = " opens the menu";
    static constexpr std::string_view kAlso = " may also be used by ";
    static constexpr std::string_view kHotFor = " is also your hotkey for ";
    static constexpr std::string_view kKeepTail = ". Keep takes it away there.";
    static constexpr std::string_view kReg = "  (registered)";
    static constexpr std::string_view kOutfits = "'s Outfits";
    static constexpr std::string_view kOnlyFor = "Only for ";
    static constexpr std::string_view kWeather = "Weather 0x";
    static constexpr std::string_view kCopied = "copied #";
    static constexpr std::string_view kAdding = "Adding $";
    static constexpr std::string_view kLimit = " (the account's limit)";
    static constexpr std::string_view kNotFound = " not found";
    static constexpr std::string_view kPartsSaved = " has no parts saved";
    static constexpr std::string_view kNotBuild = " is not in this build";
    static constexpr std::string_view kNoTracker = "No tracker on ";
    static constexpr std::string_view kTrackerGone = "Tracker removed from ";
    static constexpr std::string_view kLoading = "Loading ";
    static constexpr std::string_view kScript = "Script ";
    static constexpr std::string_view kStopped = " stopped: ";
    static constexpr std::string_view kRelSet = "Relationship set to ";
    static constexpr std::string_view kRelNo = "The relationship didn't change (reads ";
    static constexpr std::string_view kProfNo = "The profile didn't change (";
    static constexpr std::string_view kPrevVeh = "Previous vehicle kept, it may be yours: ";
    static constexpr std::string_view kStation = "Skyline Station: ";
    static constexpr std::string_view kEq = "EQ: ";
    static constexpr std::string_view kFitness = "Fitness: ";
    static constexpr std::string_view kOutfitIs = " is ";
    static constexpr std::string_view kOutfitOf = "'s outfit (you are ";
    static constexpr std::string_view kPartsDiffer = " parts differ";
    static constexpr std::string_view kNotSaved = ", not saved";
    static constexpr std::string_view kTracksIn = " tracks in ";
    static constexpr std::string_view kTracks = " tracks";
    static constexpr std::string_view kIn3s = " in 3 s";

    // > name (the current playlist)
    if (StartsWith(s, "> ") && s.size() > 2) {
        out = "> ";
        out += TrStr(s.substr(2));
        return true;
    }
    // Unavailable: ... / Missing ...
    if (StartsWith(s, kUnavailSp)) {
        out = " 不可用：";
        out += TrStr(s.substr(kUnavailSp.size()));
        return true;
    }
    // "<description> Unavailable: ..." (pages.cpp appends Missing(...) / a reason to a description)
    if (const size_t u = s.find(kUnavailSp); u != std::string_view::npos && u > 0) {
        out = TrStr(s.substr(0, u));
        out += " ";
        out += TrStr(s.substr(u + 1));
        return true;
    }
    if (StartsWithI(s, kUnavail)) {
        const std::string_view rest = s.substr(kUnavail.size());
        out = "不可用：";
        if (rest.size() > 1 && rest.back() == '.') {
            out += TrStr(rest.substr(0, rest.size() - 1));
            out += "。";
        } else {
            out += TrStr(rest);
        }
        return true;
    }
    if (StartsWithI(s, kMissing)) {
        const std::string_view rest = s.substr(kMissing.size());
        out = "缺少 ";
        if (rest.size() > 1 && rest.back() == '.') {
            out += TrStr(rest.substr(0, rest.size() - 1));
            out += "。";
        } else {
            out += TrStr(rest);
        }
        return true;
    }
    // Footer hint built with the hotkey of the item
    if (StartsWith(s, kFootHead) && EndsWith(s, kFootTail) && s.size() >= kFootHead.size() + kFootTail.size()) {
        out = "Q/E 切换   Enter 确认   Backspace 返回   ";
        out.append(s.substr(kFootHead.size(), s.size() - kFootHead.size() - kFootTail.size()));
        out += " 热键";
        return true;
    }
    if (StartsWithI(s, kPressFor)) {
        out = "请为「";
        out += TrStr(s.substr(kPressFor.size()));
        out += "」按下按键或手柄组合";
        return true;
    }
    if (StartsWithI(s, kPressAdd) && EndsWith(s, kAddTail) && s.size() >= kPressAdd.size() + kAddTail.size()) {
        out = "在选项上按 ";
        out.append(s.substr(kPressAdd.size(), s.size() - kPressAdd.size() - kAddTail.size()));
        out += " 或 Y 添加热键";
        return true;
    }
    if (StartsWithI(s, kKeep)) {
        out = "保留 ";
        out += TrStr(s.substr(kKeep.size()));
        return true;
    }
    if (StartsWithI(s, kOpenWith)) {
        out = "Skyline 打开键：";
        out += ReplaceAll(std::string(s.substr(kOpenWith.size())), " or ", " 或 ");
        return true;
    }
    if (EndsWith(s, kNeeded)) {
        out = TrStr(s.substr(0, s.size() - kNeeded.size()));
        out += " 已被其他功能占用";
        return true;
    }
    if (EndsWith(s, kOpens)) {
        out = TrStr(s.substr(0, s.size() - kOpens.size()));
        out += " 用于打开菜单";
        return true;
    }
    if (const size_t p = s.find(kAlso); p != std::string_view::npos) {
        const size_t from = p + kAlso.size();
        size_t len = s.size() > from ? s.size() - from : 0;
        if (len > 0 && s.back() == '.')
            --len;  // AskWhy() ends with a full stop, FinishBind()'s toast does not
        if (len > 0) {
            const std::string_view mods = s.substr(from, len);
            out = TrStr(s.substr(0, p));
            out += " 可能也被 ";
            out += TrMods(mods);
            out += " 占用";
            return true;
        }
    }
    if (const size_t p = s.find(kHotFor); p != std::string_view::npos && EndsWith(s, kKeepTail)) {
        const size_t from = p + kHotFor.size();
        if (s.size() > from + kKeepTail.size()) {
            out = TrStr(s.substr(0, p));
            out += " 也是「";
            out += TrStr(s.substr(from, s.size() - from - kKeepTail.size()));
            out += "」的热键。选择“保留”会从那里移除。";
            return true;
        }
    }
    if (EndsWith(s, kNotFound)) {
        out = "未找到 ";
        out += TrStr(s.substr(0, s.size() - kNotFound.size()));
        return true;
    }
    // Counts and short summaries
    if (const size_t sp = s.rfind(" on"); sp != std::string_view::npos && sp > 0 && sp + 3 == s.size() &&
        AllDigits(s.substr(0, sp))) {
        out = "已开 ";
        out.append(s.substr(0, sp));
        out += " 项";
        return true;
    }
    if (EndsWith(s, " parts")) {
        const std::string_view body = s.substr(0, s.size() - 6);
        if (const size_t p = body.find(" of "); p != std::string_view::npos && AllDigits(body.substr(0, p)) &&
                                                 AllDigits(body.substr(p + 4))) {
            out.assign(body.substr(0, p));
            out += " / ";
            out.append(body.substr(p + 4));
            out += " 个配件";
            return true;
        }
        if (AllDigits(body)) {
            out.assign(body);
            out += " 个配件";
            return true;
        }
    }
    if (const size_t p = s.find(" of "); p != std::string_view::npos && AllDigits(s.substr(0, p)) &&
                                           AllDigits(s.substr(p + 4))) {
        out.assign(s.substr(0, p));
        out += " / ";
        out.append(s.substr(p + 4));
        return true;
    }
    if (StartsWithI(s, kOption) && AllDigits(s.substr(kOption.size()))) {
        out = "选项 ";
        out.append(s.substr(kOption.size()));
        return true;
    }
    if (StartsWithI(s, kWanted) && AllDigits(s.substr(kWanted.size()))) {
        out = "通缉等级 ";
        out.append(s.substr(kWanted.size()));
        return true;
    }
    if (EndsWith(s, kReg)) {
        out = TrStr(s.substr(0, s.size() - kReg.size()));
        out += "（已登记）";
        return true;
    }
    if (EndsWith(s, ")")) {
        const size_t p = s.rfind("  (");
        if (p != std::string_view::npos && p + 3 < s.size() && AllDigits(s.substr(p + 3, s.size() - p - 4))) {
            out = TrStr(s.substr(0, p));
            out += " (";
            out.append(s.substr(p + 3, s.size() - p - 4));
            out += ")";
            return true;
        }
        const size_t q = s.rfind(" (");
        if (q != std::string_view::npos && q + 2 < s.size() && AllDigits(s.substr(q + 2, s.size() - q - 3))) {
            out = TrStr(s.substr(0, q));
            out += " (";
            out.append(s.substr(q + 2, s.size() - q - 3));
            out += ")";
            return true;
        }
    }
    if (EndsWith(s, kOutfits)) {
        out = TrStr(s.substr(0, s.size() - kOutfits.size()));
        out += "的服装";
        return true;
    }
    if (StartsWithI(s, kOnlyFor)) {
        const std::string_view rest = s.substr(kOnlyFor.size());
        const size_t u = rest.find(kUnavailSp);
        out = "仅限 ";
        if (u != std::string_view::npos) {
            out += WhoCn(rest.substr(0, u));
            out += TrStr(rest.substr(u));
        } else {
            out += TrStr(rest);
        }
        return true;
    }
    if (StartsWithI(s, kWeather)) {
        out = "未知天气 0x";
        out.append(s.substr(kWeather.size()));
        return true;
    }
    if (StartsWithI(s, kCopied)) {
        out = "已复制 #";
        out.append(s.substr(kCopied.size()));
        return true;
    }
    if (StartsWithI(s, kAdding)) {
        const std::string_view rest = s.substr(kAdding.size());
        if (EndsWith(rest, kLimit)) {
            out = "正在存入 $";
            out.append(rest.substr(0, rest.size() - kLimit.size()));
            out += "（已达上限）";
            return true;
        }
        out = "正在存入 $";
        out.append(rest);
        return true;
    }
    if (StartsWithI(s, kNoTracker)) {
        out = TrStr(s.substr(kNoTracker.size()));
        out += " 上没有追踪器";
        return true;
    }
    if (StartsWithI(s, kTrackerGone)) {
        out = "已从 ";
        out += TrStr(s.substr(kTrackerGone.size()));
        out += " 移除追踪器";
        return true;
    }
    if (EndsWith(s, kPartsSaved)) {
        out = TrStr(s.substr(0, s.size() - kPartsSaved.size()));
        out += " 没有已保存的配件";
        return true;
    }
    if (EndsWith(s, kNotBuild)) {
        out = TrStr(s.substr(0, s.size() - kNotBuild.size()));
        out += " 不在当前游戏版本中";
        return true;
    }
    if (StartsWithI(s, kLoading) && EndsWith(s, "...") && s.size() > kLoading.size() + 3) {
        out = "正在加载 ";
        out += TrStr(s.substr(kLoading.size(), s.size() - kLoading.size() - 3));
        out += "...";
        return true;
    }
    if (StartsWithI(s, kScript)) {
        if (const size_t p = s.find(kStopped); p != std::string_view::npos) {
            out = "脚本 ";
            out += TrStr(s.substr(kScript.size(), p - kScript.size()));
            out += " 已停止：";
            out += TrStr(s.substr(p + kStopped.size()));
            return true;
        }
    }
    if (StartsWithI(s, kRelSet) && AllDigits(s.substr(kRelSet.size()))) {
        out = "关系已设为 ";
        out.append(s.substr(kRelSet.size()));
        return true;
    }
    if (StartsWithI(s, kRelNo) && EndsWith(s, ")") &&
        AllDigits(s.substr(kRelNo.size(), s.size() - kRelNo.size() - 1))) {
        out = "关系没有改变（当前 ";
        out.append(s.substr(kRelNo.size(), s.size() - kRelNo.size() - 1));
        out += "）";
        return true;
    }
    if (StartsWithI(s, kProfNo) && EndsWith(s, ")") && s.size() > kProfNo.size() + 1) {
        out = "犯罪档案没有改变（";
        out += TrStr(s.substr(kProfNo.size(), s.size() - kProfNo.size() - 1));
        out += "）";
        return true;
    }
    if (StartsWithI(s, kPrevVeh)) {
        out = "已保留上一辆车，它可能是你的：";
        out += TrStr(s.substr(kPrevVeh.size()));
        return true;
    }
    if (StartsWithI(s, kStation)) {
        out = "Skyline 电台：";
        out += TrStr(s.substr(kStation.size()));
        return true;
    }
    if (StartsWithI(s, kEq)) {
        out = "均衡器：";
        out += TrStr(s.substr(kEq.size()));
        return true;
    }
    if (StartsWithI(s, kFitness)) {
        out = "健身：";
        out += TrStr(s.substr(kFitness.size()));
        return true;
    }
    // "<name> is <who>'s outfit (you are <me>)"
    if (const size_t p1 = s.find(kOutfitIs); p1 != std::string_view::npos) {
        const size_t p2 = s.find(kOutfitOf, p1 + kOutfitIs.size());
        if (p2 != std::string_view::npos && EndsWith(s, ")") && s.size() > p2 + kOutfitOf.size() + 1) {
            out = TrStr(s.substr(0, p1));
            out += " 是 ";
            out += WhoCn(s.substr(p1 + kOutfitIs.size(), p2 - p1 - kOutfitIs.size()));
            out += " 的服装（你是 ";
            out += WhoCn(s.substr(p2 + kOutfitOf.size(), s.size() - (p2 + kOutfitOf.size()) - 1));
            out += "）";
            return true;
        }
    }
    if (const size_t p = s.find(kPartsDiffer); p != std::string_view::npos) {
        const std::string_view head = s.substr(0, p);
        if (AllDigits(head)) {
            out = "有 ";
            out.append(head);
            out += " 个配件不同";
            if (EndsWith(s, kNotSaved))
                out += "，未保存";
            return true;
        }
    }
    // "<head>, not saved" (e.g. "the car can't be read, not saved")
    if (EndsWith(s, kNotSaved) && s.size() > kNotSaved.size()) {
        out = TrStr(s.substr(0, s.size() - kNotSaved.size()));
        out += "，未保存";
        return true;
    }
    if (const size_t p = s.find(kTracksIn); p != std::string_view::npos && AllDigits(s.substr(0, p))) {
        out = "共 ";
        out.append(s.substr(0, p));
        out += " 首曲目，目录 ";
        out += TrStr(s.substr(p + kTracksIn.size()));
        return true;
    }
    if (EndsWith(s, kTracks) && AllDigits(s.substr(0, s.size() - kTracks.size()))) {
        out = "共 ";
        out.append(s.substr(0, s.size() - kTracks.size()));
        out += " 首曲目";
        return true;
    }
    if (EndsWith(s, kIn3s) && AllDigits(s.substr(0, s.size() - kIn3s.size()))) {
        out.append(s.substr(0, s.size() - kIn3s.size()));
        out += " 个（3 秒内）";
        return true;
    }
    // "Place N" (auto-named saved teleport places)
    if (StartsWithI(s, kPlace) && AllDigits(s.substr(kPlace.size()))) {
        out = "地点 ";
        out.append(s.substr(kPlace.size()));
        return true;
    }
    // "No files in <folder>"
    if (StartsWithI(s, kNoFiles)) {
        out = "没有文件：";
        out += TrStr(s.substr(kNoFiles.size()));
        return true;
    }
    // "Bank unavailable: <why>" / "Not saved to your garage: <why>" / "No vehicle list at <x>"
    if (StartsWithI(s, kBankUnavail)) {
        out = "银行不可用：";
        out += TrStr(s.substr(kBankUnavail.size()));
        return true;
    }
    if (StartsWithI(s, kGarageUnavail)) {
        out = "未保存到你的车库：";
        out += TrStr(s.substr(kGarageUnavail.size()));
        return true;
    }
    if (StartsWithI(s, kVehUnreadable)) {
        out = "载具列表无法读取：";
        out += TrStr(s.substr(kVehUnreadable.size()));
        return true;
    }
    if (StartsWithI(s, kNoVehList)) {
        out = "没有载具列表：";
        out += TrStr(s.substr(kNoVehList.size()));
        return true;
    }
    // "Money is unavailable: <why>" / "money unavailable: <why>"
    if (StartsWithI(s, kMoneyUnavail1)) {
        out = "金钱不可用：";
        out += TrStr(s.substr(kMoneyUnavail1.size()));
        return true;
    }
    if (StartsWithI(s, kMoneyUnavail2)) {
        out = "金钱不可用：";
        out += TrStr(s.substr(kMoneyUnavail2.size()));
        return true;
    }
    // "the game refused it (status N)" / "status N"
    if (StartsWithI(s, kRefusedStatus) && EndsWith(s, ")") &&
        AllDigits(s.substr(kRefusedStatus.size(), s.size() - kRefusedStatus.size() - 1))) {
        out = "游戏拒绝了请求（状态 ";
        out.append(s.substr(kRefusedStatus.size(), s.size() - kRefusedStatus.size() - 1));
        out += "）";
        return true;
    }
    if (StartsWithI(s, kStatus) && AllDigits(s.substr(kStatus.size()))) {
        out = "状态 ";
        out.append(s.substr(kStatus.size()));
        return true;
    }
    // Fitness message: "strength N, cardio N, focus N"
    if (StartsWithI(s, kStrength)) {
        static constexpr std::string_view kCardio = ", cardio ", kFocus = ", focus ";
        const size_t pc = s.find(kCardio), pf = s.find(kFocus);
        if (pc != std::string_view::npos && pf != std::string_view::npos && pf > pc && pc > kStrength.size()) {
            const std::string_view a = s.substr(kStrength.size(), pc - kStrength.size());
            const std::string_view b = s.substr(pc + kCardio.size(), pf - (pc + kCardio.size()));
            const std::string_view c = s.substr(pf + kFocus.size());
            if (AllDigits(a) && AllDigits(b) && AllDigits(c)) {
                out = "力量 ";
                out += a;
                out += "，有氧 ";
                out += b;
                out += "，专注 ";
                out += c;
                return true;
            }
        }
    }
    // Wardrobe results: "on (N pieces refused)" / "nothing went on (N pieces refused)"
    if (EndsWith(s, kPiecesRefused)) {
        const size_t bodyEnd = s.size() - kPiecesRefused.size();
        bool none = false;
        size_t numFrom = 0;
        if (StartsWithI(s, kNothingOn)) {
            none = true;
            numFrom = kNothingOn.size();
        } else if (StartsWithI(s, kOn)) {
            numFrom = kOn.size();
        }
        if (numFrom > 0 && bodyEnd > numFrom && AllDigits(s.substr(numFrom, bodyEnd - numFrom))) {
            out = none ? "未能穿上（" : "已穿上（";
            out.append(s.substr(numFrom, bodyEnd - numFrom));
            out += " 件被拒绝）";
            return true;
        }
    }
    // Notification prefixes with a name or value after them
    {
        struct Pre {
            std::string_view en;
            const char* zh;
        };
        static constexpr Pre kPre[] = {
            {"Spawned ", "已生成 "},          {"Saved to ", "已保存到 "},      {"Saved ", "已保存 "},
            {"Removed ", "已移除 "},          {"Deleted ", "已删除 "},         {"Teleported to ", "已传送至 "},
            {"Registered ", "已登记 "},       {"Scrapped ", "已拆解 "},        {"The game did not remove ", "游戏没有移除 "},
            {"Now playing: ", "正在播放："},  {"Playlist: ", "播放列表："},    {"Radio: ", "电台："},
            {"Couldn't give ", "无法给予 "},  {"Reloading ", "正在重新加载 "}, {"Added ", "已添加 "},
        };
        for (const Pre& p : kPre)
            if (StartsWithI(s, p.en) && s.size() > p.en.size()) {
                out = p.zh;
                out += TrStr(s.substr(p.en.size()));
                return true;
            }
    }
    // General "Label: rest" (notifications such as "God Mode: On", "Weather: ...", "Fitness: ...")
    if (const size_t c = s.find(": "); c != std::string_view::npos && c > 0 && c <= 28) {
        const std::string_view left = s.substr(0, c);
        if (left.find('/') == std::string_view::npos && left.find('\\') == std::string_view::npos) {
            const std::string_view right = s.substr(c + 2);
            if (const char* lt = Lookup(left)) {
                out = lt;
                out += "：";
                out += TrStr(right);
                return true;
            }
            const std::string rt = TrStr(right);
            if (rt != right) {
                out.assign(left);
                out += "：";
                out += rt;
                return true;
            }
        }
    }
    return false;
}

std::string TrStr(std::string_view s) {
    if (s.empty())
        return std::string();
    const std::string tmp(s);
    return std::string(Tr(tmp.c_str()));
}

}  // namespace

void SetChinese(bool on) {
    g_zh.store(on, std::memory_order_relaxed);
}

bool IsChinese() {
    return g_zh.load(std::memory_order_relaxed);
}

const char* Tr(const char* s) {
    if (!s || !*s || !g_zh.load(std::memory_order_relaxed))
        return s;
    const std::string_view v(s);
    if (s[0] == '#')
        return s;
    bool hasAsciiLetter = false;
    for (char c : v)
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) {
            hasAsciiLetter = true;
            break;
        }
    if (!hasAsciiLetter)
        return s;
    if (s[0] == '%')
        return s;
    if (const char* t = Lookup(v))
        return t;
    if (v.find('\n') != std::string_view::npos) {
        std::string out;
        size_t from = 0;
        while (from <= v.size()) {
            const size_t nl = v.find('\n', from);
            const std::string_view line = nl == std::string_view::npos ? v.substr(from) : v.substr(from, nl - from);
            out += TrStr(line);
            if (nl == std::string_view::npos)
                break;
            out += '\n';
            from = nl + 1;
        }
        if (out != v)
            return Save(std::move(out));
    }
    std::string out;
    if (Pattern(v, out))
        return Save(std::move(out));
    return s;
}

}  // namespace menu::i18n
