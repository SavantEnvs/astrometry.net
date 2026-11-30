/* libkd: kdtree_fits_read for every data/tree/ext type, then kdtree_check and queries. */
#include "an_fuzz.h"
#include "astrometry/kdtree.h"
#include "astrometry/kdtree_fits_io.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    const char* fn = an_fuzz_write(data, size, ".kd.fits");
    if (!fn) return 0;
    kdtree_t* kd = kdtree_fits_read(fn, NULL, NULL);
    if (kd) {
        kdtree_check(kd);
        if (kd->ndim > 0 && kd->ndim <= 16 && kd->ndata > 0) {
            double qd[16];
            float qf[16];
            uint64_t qu[16];
            for (int i = 0; i < 16; i++) { qd[i] = 0.5; qf[i] = 0.5f; qu[i] = 1; }
            const void* pt = qd;
            switch (kd->treetype & KDT_EXT_MASK) {
            case KDT_EXT_FLOAT: pt = qf; break;
            case KDT_EXT_U64: pt = qu; break;
            default: break;
            }
            double d2;
            kdtree_nearest_neighbour(kd, pt, &d2);
            kdtree_qres_t* r = kdtree_rangesearch(kd, pt, 0.25);
            if (r) kdtree_free_query(r);
        }
        kdtree_fits_close(kd);
    }
    an_fuzz_done(fn);
    return 0;
}
