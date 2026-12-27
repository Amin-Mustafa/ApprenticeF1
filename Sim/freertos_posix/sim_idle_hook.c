#include <time.h>

void vApplicationIdleHook(void) {
    /* POSIX.1-2008 nanosleep (usleep isn't exposed under _POSIX_C_SOURCE=200809L).
     * port.c installs SIGALRM with sa_flags = 0, so ticks interrupt this immediately. */
    const struct timespec ts = {
        .tv_sec  = 0,
        .tv_nsec = 1000000L,
    };
    (void)nanosleep(&ts, NULL);
}