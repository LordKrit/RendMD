// GCC build of the renderer loaded by the MSVC exe / game: shared memory and interface checks.
#include "tr_local.h"
#ifdef __MINGW32__
#include <windows.h>
#include <new>
#include "../../code/ghoul2/ghoul2_gore.h"

// ucrtbase's malloc is HeapAlloc on the process heap: memory from here can be freed by the MSVC modules and back
void* operator new(size_t n)
{
	void* p = HeapAlloc(GetProcessHeap(), 0, n ? n : 1);
	if (!p) throw std::bad_alloc();
	return p;
}
void* operator new[](size_t n) { return operator new(n); }
void operator delete(void* p) noexcept { if (p) HeapFree(GetProcessHeap(), 0, p); }
void operator delete[](void* p) noexcept { operator delete(p); }
void operator delete(void* p, size_t) noexcept { operator delete(p); }
void operator delete[](void* p, size_t) noexcept { operator delete(p); }

// libstdc++'s own version keeps the DLL loaded for as long as a thread lives that has used a thread_local with a
// destructor (the scratch vectors of the cape cloth). The game loads the renderer anew at every vid_restart and
// counts on fresh statics: a DLL that stayed would think it had started already and open no window. The few
// scratch vectors are not freed instead.
extern "C" int __cxa_thread_atexit(void (*)(void*), void*, void*) noexcept { return 0; }

// sizes of Update 9 (23 Dec 2026)
static_assert(sizeof(refimport_t) == 0x210, "refimport_t differs from the game's");
static_assert(sizeof(refexport_t) == 0x4e8, "refexport_t differs from the game's");
static_assert(sizeof(refEntity_t) == 336, "refEntity_t differs from the game's");
static_assert(sizeof(trRefEntity_t) == 0x1f8, "trRefEntity_t");
static_assert(sizeof(boneInfo_t) == 0x2f8, "boneInfo_t");
static_assert(sizeof(CGhoul2Info) == 0x100, "CGhoul2Info");
static_assert(sizeof(std::vector<int>) == 24, "vector layout");
#endif
