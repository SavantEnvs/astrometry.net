/* FITS image -> source extraction: anqfits image read + pixel conversion, then simplexy_run()
 * (dsigma, dmedsmooth, dobjects, dallpeaks, dcen3x3). This is the in-process half of upstream's
 * image2xy pipeline; image2xy_files() itself reads through cfitsio, which is not part of this build. */
#include "an_fuzz.h"
#include "astrometry/anqfits.h"
#include "astrometry/qfits_image.h"
#include "astrometry/simplexy.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    const char* fn = an_fuzz_write(data, size, ".fits");
    if (!fn) return 0;
    anqfits_t* q = anqfits_open(fn);
    if (q) {
        const anqfits_image_t* im = anqfits_get_image_const(q, 0);
        /* bound the work per input: up to 256x256 pixels */
        if (im && im->width > 0 && im->height > 0 && im->width * im->height <= 65536) {
            int W, H;
            float* px = anqfits_readpix(q, 0, 0, 0, 0, 0, 0, PTYPE_FLOAT, NULL, &W, &H);
            if (px) {
                simplexy_t s;
                memset(&s, 0, sizeof(s));
                simplexy_fill_in_defaults(&s);
                s.image = px;
                s.nx = W;
                s.ny = H;
                simplexy_run(&s);
                simplexy_free_contents(&s);   /* frees px too */
            }
        }
        anqfits_close(q);
    }
    an_fuzz_done(fn);
    return 0;
}
