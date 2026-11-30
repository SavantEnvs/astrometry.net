/* WCS readers: anwcs_open (SIP/TAN via sip_qfits) and sip_read_tan_or_sip_header_file_ext,
 * then the sip.c transforms and inverse-polynomial fit on whatever parsed. */
#include "an_fuzz.h"
#include "astrometry/anwcs.h"
#include "astrometry/sip.h"
#include "astrometry/sip_qfits.h"
#include "astrometry/sip-utils.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    const char* fn = an_fuzz_write(data, size, ".wcs");
    if (!fn) return 0;
    anwcs_t* w = anwcs_open(fn, 0);
    if (w) {
        double ra, dec, x, y;
        anwcs_pixelxy2radec(w, 10.0, 20.0, &ra, &dec);
        anwcs_radec2pixelxy(w, ra, dec, &x, &y);
        (void)anwcs_imagew(w);
        anwcs_free(w);
    }
    sip_t* s = sip_read_tan_or_sip_header_file_ext(fn, 0, NULL, FALSE);
    if (s) {
        double ra, dec, x, y;
        sip_pixelxy2radec(s, 1.0, 1.0, &ra, &dec);
        sip_radec2pixelxy(s, ra, dec, &x, &y);
        if (s->a_order > 0 && s->a_order <= 9 && s->wcstan.imagew > 0 && s->wcstan.imagew < 4096 &&
            s->wcstan.imageh > 0 && s->wcstan.imageh < 4096) {
            s->ap_order = s->a_order;
            s->bp_order = s->b_order;
            sip_compute_inverse_polynomials(s, 10, 10, 0, 0, 0, 0);
        }
        sip_free(s);
    }
    an_fuzz_done(fn);
    return 0;
}
