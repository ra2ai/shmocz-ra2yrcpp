#pragma once

#include "types.h"

namespace hook {

#pragma pack(push, 16)

struct alignas(16) HookEntry {
  u32 address;
  u32 size;
  const char* name;
};

#pragma pack(pop)

}  // namespace hook

#ifdef _MSC_VER
#define HOOK_SECTION_ENTRY(hook, funcname, size)                      \
  __declspec(allocate(".syhks00")) HookEntry _hk_##hook##funcname = { \
      hook, size, #funcname}
#else
#define HOOK_SECTION_ENTRY(hook, funcname, size)                          \
  HookEntry __attribute__((section(".syhks00"))) _hk_##hook##funcname = { \
      hook, size, #funcname}
#endif

// NB. Syringe headers specify the HOOK_SECTION_ENTRY inside SyringeData::Hooks
// namespace.
#define DEFINE_HOOK(hook, funcname, size)   \
  HOOK_SECTION_ENTRY(hook, funcname, size); \
  extern "C" __declspec(dllexport) DWORD __cdecl funcname(void* R)
