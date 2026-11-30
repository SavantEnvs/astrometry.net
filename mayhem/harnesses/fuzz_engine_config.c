/* astrometry.cfg text parser: engine_parse_config_file_stream (solver/engine.c). */
#include "an_fuzz.h"
#include "astrometry/engine.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    if (size == 0) return 0;
    FILE* f = fmemopen((void*)data, size, "r");
    if (!f) return 0;
    engine_t* e = engine_new();
    if (e) {
        engine_parse_config_file_stream(e, f);
        engine_free(e);
    }
    fclose(f);
    an_fuzz_done(NULL);
    return 0;
}
