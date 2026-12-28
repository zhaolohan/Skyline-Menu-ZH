#include "features/nofilter.h"

#include "core/core.h"
#include "game/calls.h"
#include "game/mem.h"

#include <algorithm>
#include <cstdint>
#include <iterator>
#include <string>
#include <vector>

namespace features {
namespace {

// Timecycle variable values that switch each filter off (game version 1.0.2.1). group: 0 colour filter, 1 vignette
// and the screen gradient, 2 film grain, 3 lens effects, 4 heat haze.
struct Var {
    const char* name;
    float neutral;
    int group;
};
constexpr Var kVars[] = {
    // 0: colour filter
    {"color_temperature_target", 0.0f, 0},
    {"color_temperature_tint", 0.0f, 0},
    // 1: vignette and the screen gradient
    {"postfx_vignette_intensity", 0.0f, 1},
    {"postfx_grad_top_col_mult", 1.0f, 1},
    {"postfx_grad_middle_col_mult", 1.0f, 1},
    {"postfx_grad_bottom_col_mult", 1.0f, 1},
    {"postfx_grad_top_dynamic_mult", 0.0f, 1},
    {"postfx_grad_middle_dynamic_mult", 0.0f, 1},
    {"postfx_grad_bot_dynamic_mult", 0.0f, 1},
    {"postfx_grad_left_dynamic_mult", 0.0f, 1},
    {"postfx_grad_center_dynamic_mult", 0.0f, 1},
    {"postfx_grad_right_dynamic_mult", 0.0f, 1},
    {"postfx_grad_dynamic_contrast_heuristic_enable", 0.0f, 1},
    {"postfx_grad_left_col_mult", 1.0f, 1},
    {"postfx_grad_center_col_mult", 1.0f, 1},
    {"postfx_grad_right_col_mult", 1.0f, 1},
    // 2: film grain
    {"postfx_noise", 0.0f, 2},
    // 3: lens effects
    {"chrom_aberration_coeff", 0.0f, 3},
    {"chrom_aberration_coeff2", 0.0f, 3},
    {"lens_dist_coeff", 0.0f, 3},
    {"lens_dist_cube_coeff", 0.0f, 3},
    // 4: heat haze
    {"hh_ly1_minIntensity", 0.0f, 4},
    {"hh_ly1_maxIntensity", 0.0f, 4},
    {"hh_ly2_minIntensity", 0.0f, 4},
    {"hh_ly2_maxIntensity", 0.0f, 4},
    {"hh_ly3_minIntensity", 0.0f, 4},
    {"hh_ly3_maxIntensity", 0.0f, 4},
    {"hh_ly4_minIntensity", 0.0f, 4},
    {"hh_ly4_maxIntensity", 0.0f, 4},
};
constexpr int kVarCount = int(std::size(kVars));
static_assert(kVarCount == 29);

enum {
    kIdxTemp = 0,
    kIdxTint = 1,
};

constexpr const char* kUpdatePattern =
    "41 57 41 56 41 54 56 57 53 48 83 EC 48 C5 F8 29 74 24 30 C5 FA 2A 05 ?? ?? ?? ?? C5 FA 59 05 ?? ?? ?? ?? "
    "C5 FA 11 05 ?? ?? ?? ?? E8 ?? ?? ?? ?? 8B 80 CC 01 00 00";
constexpr const char* kApplyPattern =
    "56 85 C9 0F 8E ?? ?? ?? ?? C5 FA 10 05 ?? ?? ?? ?? 48 8B 05 ?? ?? ?? ?? 89 C9 45 31 C0 4C 8D 0D ?? ?? ?? ?? "
    "4C 8D 15 ?? ?? ?? ?? C5 F0 57 C9 48 C1 E1 02 48 8D 0C 49 C5 FA 5C C2 EB ?? C5 E2 59 DA C5 DA 59 E0 C5 DA 5F "
    "DB 0F 1F 80 00 00 00 00 C4 81 7A 11 9C 99 80 24 00 00";
constexpr const char* kRegPattern =
    "56 57 53 48 83 EC 20 C6 05 ?? ?? ?? ?? 01 48 89 0D ?? ?? ?? ?? C5 F8 10 02 0F B7 15 ?? ?? ?? ?? C5 F8 11 05 "
    "?? ?? ?? ?? 66 81 FA ?? ?? 77 ?? 0F B7 15 ?? ?? ?? ?? B9 ?? ?? ?? ?? E8 ?? ?? ?? ?? 0F B7 15 ?? ?? ?? ?? "
    "48 8B 0D ?? ?? ?? ?? 44 0F B7 05 ?? ?? ?? ?? BE 04 00 00 00 31 FF C6 05 ?? ?? ?? ?? 00 66 41 39 D0 74 ?? "
    "49 89 C9 45 0F B7 D0 41 FF C0 48 8B 05 ?? ?? ?? ?? 66 44 89 05 ?? ?? ?? ?? 8B 0C 31 48 83 C6 18 42 89 0C D0 "
    "42 89 7C D0 04";
constexpr const char* kSmoothTempPattern =
    "80 3D ?? ?? ?? ?? 01 0F 85 ?? ?? ?? ?? "
    "C5 F8 10 0D ?? ?? ?? ?? C5 FB 10 15 ?? ?? ?? ?? "
    "C5 F8 10 05 ?? ?? ?? ?? C5 FA 10 3D ?? ?? ?? ?? "
    "C5 FA 10 35 ?? ?? ?? ?? C5 7A 10 05 ?? ?? ?? ?? "
    "C4 E3 71 21 0D ?? ?? ?? ?? 10 C4 E3 79 21 05 ?? ?? ?? ?? 10 "
    "C5 F0 5C CA C4 E2 71 A8 C2 C5 F8 13 05 ?? ?? ?? ??";
constexpr uint8_t kUpdatePrologue[13] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x48};

struct TcEntry {
    uint32_t hash, index;
};

int32_t g_nfSlot = -1;
uintptr_t g_nfFrame = 0, g_nfFrameCap = 0;
uintptr_t g_nfCountAddr = 0, g_nfNamesAddr = 0;
uintptr_t g_nfSmoothTemp = 0;
uint32_t g_nfVarHash[kVarCount] = {};
int32_t g_nfVarIdx[kVarCount];
std::atomic<bool> g_nfResolved{false};
uint16_t g_nfLastCount = 0;
bool g_nfWasColourOn = false;

// Reads the game's timecycle name table as its count grows and maps our names to their frame indices. Called
// on the game's timecycle thread from the hook, after the game itself has filled the table in.
void ResolveVars() {
    if (!g_nfCountAddr || !g_nfNamesAddr || !g_nfFrame)
        return;
    uint16_t count = 0;
    uintptr_t table = 0;
    if (!mem::Rd(g_nfCountAddr, count) || !mem::Rd(g_nfNamesAddr, table))
        return;
    if (count == 0 || count > 8192 || table < 0x10000)
        return;  // the game has not filled its table yet: try next frame
    if (count == g_nfLastCount)
        return;
    std::vector<TcEntry> buf(count);
    if (!mem::Read(table, buf.data(), size_t(count) * sizeof(TcEntry)))
        return;
    g_nfLastCount = count;
    int found = 0;
    for (int j = 0; j < kVarCount; ++j)
        if (g_nfVarIdx[j] >= 0)
            ++found;
    for (const TcEntry& e : buf) {
        for (int j = 0; j < kVarCount; ++j) {
            if (g_nfVarIdx[j] >= 0 || g_nfVarHash[j] != e.hash)
                continue;
            if (uintptr_t(e.index) < g_nfFrameCap) {
                g_nfVarIdx[j] = int32_t(e.index);
                ++found;
            }
            break;
        }
        if (found == kVarCount)
            break;
    }
    if (found == kVarCount)
        g_nfResolved.store(true, std::memory_order_release);
    LOG_I("features: nofilter: resolved %d/%d timecycle values (%u in table)", found, kVarCount, unsigned(count));
}

float FrameValue(int32_t idx) {
    if (idx < 0)
        return 0.0f;
    float v = 0.0f;
    mem::Rd(g_nfFrame + uintptr_t(idx) * sizeof(float), v);
    return v;
}

// Writes the freshly computed timecycle colour values straight into the smoothed globals the renderer reads.
void RestoreSmoothColour() {
    if (!g_nfSmoothTemp || g_nfVarIdx[kIdxTemp] < 0 || g_nfVarIdx[kIdxTint] < 0)
        return;
    const float gameTemp = FrameValue(g_nfVarIdx[kIdxTemp]);
    const float gameTint = FrameValue(g_nfVarIdx[kIdxTint]);
    mem::Wr(g_nfSmoothTemp, gameTemp);
    mem::Wr(g_nfSmoothTemp + sizeof(float), gameTint);
}

void ApplyNoFilter(bool colour, bool vignette, bool grain, bool lens, bool haze) {
    if (!g_nfResolved.load(std::memory_order_acquire))
        ResolveVars();
    const bool on[5] = {colour, vignette, grain, lens, haze};
    if (colour) {
        const int tempPct = std::clamp(g_nfTempStrength.load(std::memory_order_relaxed), 0, 100);
        const int tintPct = std::clamp(g_nfTintStrength.load(std::memory_order_relaxed), 0, 100);
        const float gameTemp = FrameValue(g_nfVarIdx[kIdxTemp]);
        const float gameTint = FrameValue(g_nfVarIdx[kIdxTint]);
        const float outTemp = gameTemp * (1.0f - float(tempPct) * 0.01f);
        const float outTint = gameTint * (1.0f - float(tintPct) * 0.01f);
        if (g_nfVarIdx[kIdxTemp] >= 0)
            mem::Wr(g_nfFrame + uintptr_t(g_nfVarIdx[kIdxTemp]) * sizeof(float), outTemp);
        if (g_nfVarIdx[kIdxTint] >= 0)
            mem::Wr(g_nfFrame + uintptr_t(g_nfVarIdx[kIdxTint]) * sizeof(float), outTint);
        if (g_nfSmoothTemp) {
            mem::Wr(g_nfSmoothTemp, outTemp);
            mem::Wr(g_nfSmoothTemp + sizeof(float), outTint);
        }
    }
    for (int i = 2; i < kVarCount; ++i) {
        const int32_t idx = g_nfVarIdx[i];
        if (idx < 0 || !on[kVars[i].group])
            continue;
        mem::Wr(g_nfFrame + uintptr_t(idx) * sizeof(float), kVars[i].neutral);
    }
}

void OnTimecycleUpdate(void*, host::Regs* r) {
    const bool colour = g_nfColour.load(std::memory_order_relaxed);
    const bool vignette = g_nfVignette.load(std::memory_order_relaxed);
    const bool grain = g_nfGrain.load(std::memory_order_relaxed);
    const bool lens = g_nfLens.load(std::memory_order_relaxed);
    const bool haze = g_nfHaze.load(std::memory_order_relaxed);
    const bool compare = g_nfCompare.load(std::memory_order_relaxed);
    const bool anyActive = !compare && (colour || vignette || grain || lens || haze);
    const bool needRestore = g_nfWasColourOn && (compare || !colour);
    if (!anyActive && !needRestore)
        return;
    const uintptr_t orig = *reinterpret_cast<const uintptr_t*>(r->slot);
    if (!orig)
        return;
    using UpdateFn = uint64_t(GAMECALL*)(uint64_t, uint64_t, uint64_t, uint64_t);
    r->rax = reinterpret_cast<UpdateFn>(orig)(r->rcx, r->rdx, r->r8, r->r9);
    r->skip = 1;
    if (!g_nfResolved.load(std::memory_order_acquire))
        ResolveVars();
    if (needRestore) {
        RestoreSmoothColour();
        g_nfWasColourOn = false;
    }
    if (anyActive) {
        ApplyNoFilter(colour, vignette, grain, lens, haze);
        g_nfWasColourOn = colour;
    }
}

}  // namespace

void LocateNoFilter() {
    g_nfSmoothTemp = 0;
    g_nfWasColourOn = false;
    std::string why;
    std::vector<uintptr_t> hits;
    auto unique = [&](const char* pattern, const char* what, uintptr_t& out) {
        const size_t n = mem::FindAll(pattern, hits, 2);
        if (n != 1 || hits.size() != 1) {
            why = std::string(what) + " signature matched " + std::to_string(n) + " places";
            return false;
        }
        out = hits[0];
        return true;
    };
    uintptr_t update = 0, apply = 0, reg = 0;
    if (!unique(kUpdatePattern, "timecycle update", update) || !unique(kApplyPattern, "timecycle apply", apply) ||
        !unique(kRegPattern, "timecycle register", reg)) {
        g_nfWhy = why;
        LOG_W("features: nofilter unavailable: %s", g_nfWhy.c_str());
        return;
    }
    const uintptr_t frameOwner = mem::RelTarget(apply + 0x20, apply + 0x24);
    const uintptr_t frame = frameOwner + 0x2480;
    if (!frameOwner || !mem::InTitle(frame) || (frame & 3) != 0) {
        g_nfWhy = "timecycle frame table unreadable";
        LOG_W("features: nofilter unavailable: %s", g_nfWhy.c_str());
        return;
    }
    const uintptr_t end = core::TitleBase() + core::TitleSize();
    const uintptr_t frameCap = frame < end ? (end - frame) / sizeof(float) : 0;
    if (!frameCap) {
        g_nfWhy = "timecycle frame table empty";
        LOG_W("features: nofilter unavailable: %s", g_nfWhy.c_str());
        return;
    }
    const uintptr_t namesAddr = mem::RelTarget(reg + 0x77, reg + 0x7B);
    const uintptr_t countAddr = mem::RelTarget(reg + 0x52, reg + 0x56);
    if (!mem::InTitle(namesAddr) || !mem::InTitle(countAddr)) {
        g_nfWhy = "timecycle name table unreadable";
        LOG_W("features: nofilter unavailable: %s", g_nfWhy.c_str());
        return;
    }
    g_nfFrame = frame;
    g_nfFrameCap = frameCap;
    g_nfCountAddr = countAddr;
    g_nfNamesAddr = namesAddr;
    g_nfResolved.store(false, std::memory_order_relaxed);
    g_nfLastCount = 0;
    for (int i = 0; i < kVarCount; ++i) {
        g_nfVarHash[i] = Joaat(kVars[i].name);
        g_nfVarIdx[i] = -1;
    }
    std::string err;
    g_nfSlot = core::HookAt(update, kUpdatePrologue, sizeof(kUpdatePrologue), "timecycle update", OnTimecycleUpdate,
                            nullptr, err);
    if (g_nfSlot < 0) {
        g_nfFrame = g_nfFrameCap = g_nfCountAddr = g_nfNamesAddr = 0;
        g_nfWhy = err;
        LOG_W("features: nofilter unavailable: %s", g_nfWhy.c_str());
        return;
    }
    std::string smoothWhy;
    uintptr_t smooth = 0;
    const size_t smoothN = mem::FindAll(kSmoothTempPattern, hits, 2);
    if (smoothN != 1 || hits.size() != 1) {
        smoothWhy = "signature matched " + std::to_string(smoothN) + " places";
    } else {
        const uintptr_t smoothHit = hits[0];
        const uintptr_t st1 = mem::RelTarget(smoothHit + 0x19, smoothHit + 0x1D);
        const uintptr_t st2 = mem::RelTarget(smoothHit + 0x5E, smoothHit + 0x62);
        if (st1 && st1 == st2 && mem::InTitle(st1) && mem::InTitle(st1 + sizeof(float)) && (st1 & 3) == 0)
            smooth = st1;
        else
            smoothWhy = "state references did not check out";
    }
    if (smooth) {
        g_nfSmoothTemp = smooth;
        LOG_I("features: nofilter: smoothTemp %s", mem::Describe(smooth).c_str());
    } else {
        LOG_W("features: nofilter: smoothTemp not located (%s); colour smoothing stays native", smoothWhy.c_str());
    }
    g_nfWhy.clear();
    LOG_I("features: nofilter: hooked timecycle update at %s, frame %s", mem::Describe(update).c_str(),
          mem::Describe(frame).c_str());
}

void ShutdownNoFilter() {
    core::Unhook(g_nfSlot);
}

}  // namespace features
