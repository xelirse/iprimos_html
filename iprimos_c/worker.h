#ifndef WORKER_H
#define WORKER_H

#include <stdint.h>
#include <SDL2/SDL_thread.h>
#include "blockstore.h"

extern volatile int      g_cancel;
extern volatile int      g_worker_done;
extern volatile int      g_worker_cancelled;
extern volatile int      g_worker_mem_error;
extern volatile uint64_t g_prog_cur;
extern volatile uint64_t g_prog_max;
extern volatile uint64_t g_worker_start_ms;
extern volatile uint64_t g_start_wall_ms;
extern volatile uint64_t g_comb_result;
extern volatile uint64_t g_comb_partial;
extern uint64_t          g_comb_n;
extern SDL_Thread*       g_thread;

extern volatile uint64_t g_ram_limit;
extern volatile int      g_save_requested;
extern volatile int      g_session_autosave;
extern volatile uint64_t g_last_autosave_ms;
extern volatile uint64_t g_autosave_interval_ms;

extern BlockStore* g_active_small;
extern BlockStore* g_active_large;
extern BlockStore* g_resume_small;
extern BlockStore* g_resume_large;
extern uint64_t    g_resume_p;
extern volatile int g_resume_valid;

#endif
