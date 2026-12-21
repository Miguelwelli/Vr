#include "natives/invoker.hpp"

namespace Natives {

uintptr_t Invoker::g_table = 0;
RangeSet  Invoker::g_ranges;

bool Invoker::Initialize(uintptr_t table_addr, const RangeSet& ranges) {
    if (table_addr == 0) return false;
    g_table  = table_addr;
    g_ranges = ranges;
    return true;
}

bool Invoker::IsReady() { return g_table != 0; }

uintptr_t Invoker::TableAddress() { return g_table; }

NativeHandlerFn Invoker::GetHandler(uint64_t hash) {
    if (g_table == 0 || hash == 0) return nullptr;
    return FindNativeHandler(g_table, g_ranges, hash);
}

} // namespace Natives
