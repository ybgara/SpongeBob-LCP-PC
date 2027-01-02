// SwitchToFiber milik game (0x1C9392): pindahkan juga eksekusi host, bukan hanya esp guest
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <unordered_map>

#include "xdk/hle.h"

X86_EXTERN_FUNC(__imp__sub_001C9392);

namespace {
constexpr uint32_t kFiberStart = 0x1C92AE;

struct Start {
    X86Context* ctx;
    uint8_t* base;
    uint32_t fn;
};

thread_local std::unordered_map<uint32_t, void*> g_fibers;  // fiber guest -> fiber Windows

void WINAPI FiberMain(void* p) {
    Start s = *static_cast<Start*>(p);
    x86_icall(*s.ctx, s.base, s.fn);
    ExitThread(0);
}
}  // namespace

X86_FUNC(sub_001C9392) {
    uint32_t tlsArray = X86_MEM32(ctx.fs_base + 4u);
    uint32_t tls = X86_MEM32(tlsArray + X86_MEM32(0x315EBCu) * 4u);
    uint32_t prev = X86_MEM32(tls + 4u);
    uint32_t next = X86_MEM32(ctx.esp + 4u);

    __imp__sub_001C9392(ctx, base);  // tukar stack dan register guest
    if (prev == next) return;

    if (!IsThreadAFiber()) ConvertThreadToFiberEx(nullptr, FIBER_FLAG_FLOAT_SWITCH);
    g_fibers[prev] = GetCurrentFiber();

    uint32_t resume = X86_MEM32(ctx.esp - 8u);  // alamat yang baru saja di-"ret"
    auto it = g_fibers.find(next);
    if (resume != kFiberStart && it != g_fibers.end()) {
        SwitchToFiber(it->second);
        return;
    }

    // fiber baru (atau alamat lama yang dipakai ulang)
    if (it != g_fibers.end()) DeleteFiber(it->second);
    Start start{&ctx, base, resume};
    void* fiber = CreateFiberEx(64 * 1024, 16 * 1024 * 1024, FIBER_FLAG_FLOAT_SWITCH, FiberMain, &start);
    if (!fiber) x86_trap(ctx, resume, "CreateFiberEx gagal");
    g_fibers[next] = fiber;
    SwitchToFiber(fiber);
}

// XInputPoll: handle SDK selalu siap dibaca
extern bool g_cheat[10];
extern bool g_cheat_ulang;
// XInputPoll + penerapan cheat di thread game
X86_FUNC(sub_002D3DAD) {
 static bool sudah[9];
 if (g_cheat_ulang) { for (bool& s : sudah) s = false; g_cheat_ulang = false; }
 if (X86_MEM32(0x315C3Cu) != 0) {
  for (int i = 0; i < 9; i++) {
   bool mau = g_cheat[i] || g_cheat[9];
   if (mau && !sudah[i]) {
    X86Context saved = ctx;
    uint32_t obj = ctx.esp - 0x80;
    X86_MEM32(obj + 0x18) = obj + 0x50;
    X86_MEM32(obj + 0x24) = 0;
    X86_MEM16(obj + 0x48) = 1;
    X86_MEM32(obj + 0x50) = 1;
    X86_MEM32(obj + 0x54) = i;
    ctx.esp = obj - 0x10;
    X86_MEM32(ctx.esp) = 0;
    X86_MEM32(ctx.esp + 4) = obj;
    x86_icall(ctx, base, 0x000BFF30u);
    ctx = saved;
   }
   sudah[i] = mau;
  }
 }
 ctx.eax = 0;
 ctx.esp += 8;
}

// isi tabel HRTF yang dilewati DirectSoundUseFullHRTF versi SDK
X86_EXTERN_FUNC(__imp__sub_002497D9);
X86_FUNC(sub_002497D9) {
    if (X86_MEM32(0x26584Cu) == 0) {
        X86Context saved = ctx;
        ctx.esp -= 4;
        X86_MEM32(ctx.esp) = 0;
        x86_icall(ctx, base, 0x24AFE3u);
        ctx = saved;
    }
    __imp__sub_002497D9(ctx, base);
}
