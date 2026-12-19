#include "worker.h"

volatile int      g_cancel = 0;
volatile int      g_worker_done = 0;
volatile int      g_worker_cancelled = 0;
volatile int      g_worker_mem_error = 0;
volatile uint64_t g_prog_cur = 0;
volatile uint64_t g_prog_max = 0;
volatile uint64_t g_worker_start_ms = 0;
volatile uint64_t g_start_wall_ms = 0;
volatile uint64_t g_comb_result = 0;
volatile uint64_t g_comb_partial = 0;
uint64_t          g_comb_n = 0;
SDL_Thread*       g_thread = NULL;

volatile uint64_t g_ram_limit = 8ULL * 1024ULL * 1024ULL * 1024ULL;
volatile int      g_save_requested = 0;
volatile int      g_session_autosave = 0;
volatile uint64_t g_last_autosave_ms = 0;
volatile uint64_t g_autosave_interval_ms = 15ULL * 60ULL * 1000ULL;

BlockStore* g_active_small = NULL;
BlockStore* g_active_large = NULL;
BlockStore* g_resume_small = NULL;
BlockStore* g_resume_large = NULL;
uint64_t    g_resume_p = 0;
volatile int g_resume_valid = 0;
