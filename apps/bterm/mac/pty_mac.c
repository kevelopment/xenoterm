// Reads terminal output on macOS (worker.blood).
#include <errno.h>
#include <sched.h>
#include <stdint.h>
#include <stdlib.h>
#include <unistd.h>

/// macOS hands over at most this much per read.
enum { FULL_READ = 1000, YIELDS = 64 };

/// Reads what the non-blocking `fd` has, up to `cap` bytes. A program that prints a lot fills the next
/// piece within microseconds, and going to sleep in between halves the speed, so after a full piece this
/// waits a moment for the next one. Returns 0 when there is nothing or `fd` has ended.
uint64_t xeno_read_burst(int32_t fd, uint8_t *into, uint64_t cap) {
    uint64_t got = 0;
    int yields = 0;
    while (got < cap) {
        ssize_t n = read(fd, into + got, cap - got);
        if (n > 0) {
            got += (uint64_t)n;
            yields = n >= FULL_READ ? YIELDS : 0;
        } else if (n < 0 && errno == EINTR) {
            continue;
        } else if (n < 0 && errno == EAGAIN && yields > 0) {
            yields--;
            sched_yield();
        } else {
            break;
        }
    }
    return got;
}

/// Info.plist sets MallocLargeCache=0, which macOS reads before the program starts: freed scrollback then
/// goes back to the system instead of staying with the app. The shells must not inherit it.
void xeno_drop_malloc_setting(void) { unsetenv("MallocLargeCache"); }
