/* fitstable: generic BINTABLE reader with type conversion, across extensions. */
#include "an_fuzz.h"
#include "astrometry/fitstable.h"
#include "astrometry/bl.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    const char* fn = an_fuzz_write(data, size, ".fits");
    if (!fn) return 0;
    fitstable_t* t = fitstable_open_mixed(fn);
    if (t) {
        for (int ext = 0; ext < 4; ext++) {
            /* fitstable_open_mixed() starts at the primary HDU, which usually has no table:
             * the column API requires an open table (t->table), as upstream's callers ensure. */
            if (t->table && fitstable_nrows(t) <= 100000) {
                sl* names = fitstable_get_fits_column_names(t, NULL);
                if (names) {
                    size_t nn = sl_size(names);
                    if (nn > 16) nn = 16;
                    for (size_t i = 0; i < nn; i++) {
                        const char* nm = sl_get(names, i);
                        free(fitstable_read_column(t, nm, TFITS_BIN_TYPE_D));
                        free(fitstable_read_column_array(t, nm, TFITS_BIN_TYPE_D));
                        free(fitstable_read_column(t, nm, TFITS_BIN_TYPE_J));
                    }
                    sl_free2(names);
                }
            }
            if (fitstable_open_next_extension(t))
                break;
        }
        fitstable_close(t);
    }
    an_fuzz_done(fn);
    return 0;
}
