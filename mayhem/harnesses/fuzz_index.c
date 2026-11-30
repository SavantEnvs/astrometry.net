/* index_load(): an astrometry.net index (quadfile + code kd-tree + star kd-tree in one FITS file):
 * fitsbin chunks, quadfile.c, codekd.c, starkd.c and libkd's FITS tree loaders. */
#include "an_fuzz.h"
#include "astrometry/index.h"
#include "astrometry/quadfile.h"
#include "astrometry/starkd.h"
#include "astrometry/codekd.h"
#include "astrometry/starutil.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    const char* fn = an_fuzz_write(data, size, ".fits");
    if (!fn) return 0;
    index_t* ix = index_load(fn, 0, NULL);
    if (ix) {
        unsigned int stars[DQMAX];
        int nq = ix->nquads < 16 ? ix->nquads : 16;
        for (int q = 0; q < nq; q++)
            quadfile_get_stars(ix->quads, q, stars);
        int ns = ix->nstars < 16 ? ix->nstars : 16;
        for (int s = 0; s < ns; s++) {
            double xyz[3];
            startree_get(ix->starkd, s, xyz);
        }
        index_free(ix);
    }
    an_fuzz_done(fn);
    return 0;
}
