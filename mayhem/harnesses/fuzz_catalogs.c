/* Catalog record decoders (catalogs/libcatalogs.a): Tycho-2 / 2MASS fixed-width text and
 * USNO-B / NOMAD / UCAC3/4/5 packed binary records. The first byte selects the decoder; the rest
 * is copied into a zero-padded buffer of that format's record size (each decoder's contract is a
 * full record: it reads exactly RECORD_SIZE bytes, or a NUL-terminated line for 2MASS). */
#include "an_fuzz.h"
#include "tycho2.h"
#include "2mass.h"
#include "usnob.h"
#include "nomad.h"
#include "ucac3.h"
#include "ucac4.h"
#include "ucac5.h"

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    if (size < 1) return 0;
    int which = data[0] % 8;
    data++; size--;
    size_t rec;
    switch (which) {
    case 0: rec = TYCHO_RECORD_SIZE; break;
    case 1: rec = TYCHO_SUPPLEMENT_RECORD_SIZE; break;
    case 2: rec = size; break;              /* 2MASS: '|'-separated text line */
    case 3: rec = USNOB_RECORD_SIZE; break;
    case 4: rec = NOMAD_RECORD_SIZE; break;
    case 5: rec = UCAC3_RECORD_SIZE; break;
    case 6: rec = UCAC4_RECORD_SIZE; break;
    default: rec = UCAC5_RECORD_SIZE; break;
    }
    if (size > rec) size = rec;
    char* buf = calloc(1, rec + 1);
    if (!buf) return 0;
    memcpy(buf, data, size);
    switch (which) {
    case 0: { tycho2_entry t; tycho2_parse_entry(buf, &t); break; }
    case 1: { tycho2_entry t; tycho2_supplement_parse_entry(buf, &t); break; }
    case 2: { twomass_entry t; twomass_parse_entry(&t, buf); break; }
    case 3: { usnob_entry t; usnob_parse_entry((unsigned char*)buf, &t); break; }
    case 4: { nomad_entry t; nomad_parse_entry(&t, buf); break; }
    case 5: { ucac3_entry t; ucac3_parse_entry(&t, buf); break; }
    case 6: { ucac4_entry t; ucac4_parse_entry(&t, buf); break; }
    default: { ucac5_entry t; ucac5_parse_entry(&t, buf, 2000.0f); break; }
    }
    free(buf);
    an_fuzz_done(NULL);
    return 0;
}
