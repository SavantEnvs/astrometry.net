/* xylist / rdlist readers (util/xylist.c, rdlist.c on top of fitstable.c). */
#include "an_fuzz.h"
#include "astrometry/xylist.h"
#include "astrometry/rdlist.h"
#include "astrometry/starxy.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    const char* fn = an_fuzz_write(data, size, ".xyls");
    if (!fn) return 0;
    xylist_t* xl = xylist_open(fn);
    if (xl) {
        int n = xylist_n_fields(xl);
        if (n > 8) n = 8;
        for (int i = 1; i <= n; i++) {
            starxy_t* s = xylist_read_field_num(xl, i, NULL);
            if (s) starxy_free(s);
        }
        xylist_close(xl);
    }
    errors_clear_stack();
    rdlist_t* rl = rdlist_open(fn);
    if (rl) {
        int n = rdlist_n_fields(rl);
        if (n > 8) n = 8;
        for (int i = 1; i <= n; i++) {
            rd_t* r = rdlist_read_field_num(rl, i, NULL);
            if (r) rd_free(r);
        }
        rdlist_close(rl);
    }
    an_fuzz_done(fn);
    return 0;
}
