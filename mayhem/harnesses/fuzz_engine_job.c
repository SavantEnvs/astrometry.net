/* engine_read_job_file(): parse an .axy job (FITS xylist header -> onefield/solver parameters).
 * The job is parsed only, never run (running needs index files). */
#include "an_fuzz.h"
#include "astrometry/engine.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    const char* fn = an_fuzz_write(data, size, ".axy");
    if (!fn) return 0;
    engine_t* e = engine_new();
    if (e) {
        job_t* j = engine_read_job_file(e, fn);
        if (j) job_free(j);
        engine_free(e);
    }
    an_fuzz_done(fn);
    return 0;
}
