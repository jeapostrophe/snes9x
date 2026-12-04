/* retro-trainer's write-watch: the instruction that wrote a watched byte of work RAM.

   A frontend calls the exported `rt_write_watch` (libretro/libretro.cpp) with a range of the
   bytes `retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM)` hands out, and a callback; every write
   the emulated machine makes to one of those bytes then calls it once per byte, after the
   write, with the byte's address, its new value, the address of the 65816 instruction that
   wrote it (bank:PC of its opcode) and `RT_WW_DMA` when a DMA channel wrote it (the PC is then
   the instruction running when the DMA ran). A stack push of an interrupt names the instruction
   before it. With no watch set (the default, and `rt_write_watch(NULL, 0, NULL, NULL)`), every
   write site costs one test of `rt_ww.cb`, and nothing the machine does changes. */
#ifndef RT_WRITE_WATCH_H
#define RT_WRITE_WATCH_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*rt_write_watch_cb)(void *user, const uint8_t *byte, uint8_t value, uint32_t pc,
                                  uint32_t flags);

#define RT_WW_DMA 1u

struct rt_write_watch_state
{
	uintptr_t lo, hi; /* [lo, hi) */
	rt_write_watch_cb cb;
	void *user;
	uint32_t pc; /* the instruction running, kept only while a watch is set */
};

extern struct rt_write_watch_state rt_ww;

static inline void rt_ww_wrote_slow(const uint8_t *p, size_t n, uint32_t flags)
{
	uintptr_t a = (uintptr_t) p;
	if (a + n <= rt_ww.lo || a >= rt_ww.hi)
		return;
	for (size_t i = 0; i < n; i++)
		if (a + i >= rt_ww.lo && a + i < rt_ww.hi)
			rt_ww.cb(rt_ww.user, p + i, p[i], rt_ww.pc, flags);
}

#define RT_WW_WROTE(p, n, flags) \
	do { if (rt_ww.cb) rt_ww_wrote_slow((const uint8_t *) (p), (n), (flags)); } while (0)

#ifdef __cplusplus
}
#endif

#endif
