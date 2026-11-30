/* qfits-an: anqfits_open + per-extension header, table and image readers (pixel conversion). */
#include "an_fuzz.h"
#include "astrometry/anqfits.h"
#include "astrometry/qfits_header.h"
#include "astrometry/qfits_table.h"
#include "astrometry/qfits_image.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    const char* fn = an_fuzz_write(data, size, ".fits");
    if (!fn) return 0;
    anqfits_t* q = anqfits_open(fn);
    if (q) {
        int n = anqfits_n_ext(q);
        if (n > 8) n = 8;
        for (int e = 0; e < n; e++) {
            const qfits_header* h = anqfits_get_header_const(q, e);
            if (h) {
                char* s = qfits_header_getstr(h, "OBJECT");
                (void)s;
                (void)qfits_header_getint(h, "NAXIS", 0);
                (void)qfits_header_getdouble(h, "CRVAL1", 0);
                char* ls = fits_get_long_string(h, "HISTORY");
                free(ls);
            }
            qfits_table* t = anqfits_get_table(q, e);
            if (t) {
                int nc = t->nc < 16 ? t->nc : 16;
                for (int c = 0; c < nc; c++) {
                    int nr = t->nr < 1000 ? t->nr : 1000;
                    unsigned char* col = qfits_query_column_seq(t, c, 0, nr);
                    free(col);
                }
                qfits_table_close(t);
            }
            const anqfits_image_t* im = anqfits_get_image_const(q, e);
            if (im && im->width > 0 && im->height > 0 &&
                im->width * im->height <= 1 << 20) {
                int W, H;
                float* px = anqfits_readpix(q, e, 0, 0, 0, 0, 0, PTYPE_FLOAT, NULL, &W, &H);
                free(px);
            }
        }
        anqfits_close(q);
    }
    an_fuzz_done(fn);
    return 0;
}
