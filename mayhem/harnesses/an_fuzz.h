/* Shared helpers for the astrometry.net libFuzzer harnesses.
 * Nearly every astrometry.net reader takes a FILENAME (and mmaps it), so each harness writes the
 * fuzz input to a private temp file under $TMPDIR (fallback /tmp) and calls the public *_open API. */
#ifndef AN_FUZZ_H
#define AN_FUZZ_H
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "astrometry/log.h"
#include "astrometry/errors.h"
#include "astrometry/fitsioutils.h"

static char an_fuzz_path[4096];

/* Quiet the logger once; it is process-global but not influenced by inputs. */
static void an_fuzz_init(void) {
    static int done = 0;
    if (done) return;
    done = 1;
    log_init(LOG_NONE);
    errors_log_to(NULL);
    fits_use_error_system();
}

/* Write data to a fresh temp file; returns its path or NULL. */
static const char* an_fuzz_write(const uint8_t* data, size_t size, const char* suffix) {
    const char* tmp = getenv("TMPDIR");
    if (!tmp || !*tmp) tmp = "/tmp";
    snprintf(an_fuzz_path, sizeof(an_fuzz_path), "%s/anfuzz-XXXXXX%s", tmp, suffix ? suffix : "");
    int fd = mkstemps(an_fuzz_path, suffix ? (int)strlen(suffix) : 0);
    if (fd < 0) return NULL;
    size_t off = 0;
    while (off < size) {
        ssize_t n = write(fd, data + off, size - off);
        if (n <= 0) { close(fd); unlink(an_fuzz_path); return NULL; }
        off += (size_t)n;
    }
    close(fd);
    return an_fuzz_path;
}

/* Remove the temp file and reset the per-thread error stack so no state leaks across inputs. */
static void an_fuzz_done(const char* path) {
    if (path) unlink(path);
    errors_clear_stack();
}
#endif
