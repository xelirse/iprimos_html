#ifndef WORKER_H
#define WORKER_H

#include <stdint.h>
#include <SDL2/SDL_thread.h>

extern volatile int      g_cancel;
extern volatile int      g_worker_done;
extern volatile int      g_worker_cancelled;
extern volatile int      g_worker_mem_error;
extern volatile uint64_t g_prog_cur;
extern volatile uint64_t g_prog_max;
extern volatile uint64_t g_worker_start_ms;
extern volatile uint64_t g_start_wall_ms;
extern volatile uint64_t g_comb_result;
extern uint64_t          g_comb_n;
extern SDL_Thread*       g_thread;
extern volatile uint64_t g_comb_partial;
extern volatile uint64_t g_ram_limit;
#endif
