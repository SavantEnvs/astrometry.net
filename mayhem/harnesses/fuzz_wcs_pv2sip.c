/* wcs_pv2sip_header(): parse a FITS header with TPV (PV) distortion terms and fit a SIP solution.
 * Reaches fits_update_value() (util/fitsioutils.c, upstream fix 74ee194e04 use-after-free),
 * tan_read_header and sip-utils. */
#include "an_fuzz.h"
#include "astrometry/anqfits.h"
#include "astrometry/wcs-pv2sip.h"
#include "astrometry/sip.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    const char* fn = an_fuzz_write(data, size, ".wcs");
    if (!fn) return 0;
    anqfits_t* q = anqfits_open(fn);
    if (q) {
        qfits_header* h = anqfits_get_header(q, 0);
        if (h) {
            /* Try both the auto-detected and forced-TAN paths.
               Small image (100x100) and big step keep the PV->SIP fit bounded. */
            for (int forcetan = 0; forcetan < 2; forcetan++) {
                qfits_header* hc = qfits_header_copy(h);
                sip_t* s = wcs_pv2sip_header(hc, NULL, 0, 20.0, 0, 0, 0, 0,
                                             100, 100, 3, forcetan, 0);
                if (s) {
                    double ra, dec;
                    sip_pixelxy2radec(s, 50.0, 50.0, &ra, &dec);
                    sip_free(s);
                }
                qfits_header_destroy(hc);
            }
            qfits_header_destroy(h);
        }
        anqfits_close(q);
    }
    an_fuzz_done(fn);
    return 0;
}
