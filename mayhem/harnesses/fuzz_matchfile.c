/* matchfile reader (util/matchfile.c): struct-mapped MatchObj rows.
 *
 * A matchfile's BINTABLE header alone is 4 FITS blocks (36 columns), larger than the inputs the
 * fuzzer generates, so two input modes are used:
 *   - an input that starts with "SIMPLE" is a whole FITS file and is parsed as-is (header fuzzing);
 *   - anything else is ROW DATA: it is appended to a valid matchfile header (built once with the
 *     public writer API) whose NAXIS2 is set to the number of whole rows in the input.
 * Both go through the public matchfile_open()/matchfile_read_match() path. */
#include "an_fuzz.h"
#include "astrometry/matchfile.h"
#include "astrometry/matchobj.h"

static unsigned char* tmpl;      /* primary + extension header, up to the data start */
static size_t tmpl_len, naxis2_off, rowlen;

static void build_template(void) {
    const char* tmp = getenv("TMPDIR");
    char path[4096];
    snprintf(path, sizeof(path), "%s/anfuzz-tmplXXXXXX", (tmp && *tmp) ? tmp : "/tmp");
    int fd = mkstemp(path);
    if (fd < 0) return;
    close(fd);
    matchfile* m = matchfile_open_for_writing(path);
    if (!m) { unlink(path); return; }
    matchfile_write_headers(m);
    matchfile_fix_headers(m);
    matchfile_close(m);
    FILE* f = fopen(path, "rb");
    if (f) {
        fseek(f, 0, SEEK_END);
        long n = ftell(f);
        fseek(f, 0, SEEK_SET);
        tmpl = malloc(n > 0 ? n : 1);
        if (tmpl && n > 0 && fread(tmpl, 1, n, f) == (size_t)n) tmpl_len = n;
        fclose(f);
    }
    unlink(path);
    /* locate the extension's NAXIS1 / NAXIS2 cards (second HDU, card-aligned) */
    for (size_t off = 2880; off + 80 <= tmpl_len; off += 80) {
        if (!memcmp(tmpl + off, "NAXIS1  =", 9)) rowlen = strtoul((char*)tmpl + off + 10, NULL, 10);
        if (!memcmp(tmpl + off, "NAXIS2  =", 9)) naxis2_off = off;
    }
    if (!rowlen || !naxis2_off) tmpl_len = 0;
}

int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    an_fuzz_init();
    static int inited = 0;
    if (!inited) { inited = 1; build_template(); }
    const char* fn;
    if ((size >= 6 && !memcmp(data, "SIMPLE", 6)) || !tmpl_len) {
        fn = an_fuzz_write(data, size, ".match");
    } else {
        size_t nrows = size / rowlen;
        unsigned char* buf = malloc(tmpl_len + size);
        if (!buf) return 0;
        memcpy(buf, tmpl, tmpl_len);
        char card[81];
        snprintf(card, sizeof(card), "NAXIS2  = %20zu / number of rows%*s", nrows, 35, "");
        memcpy(buf + naxis2_off, card, 80);
        memcpy(buf + tmpl_len, data, size);
        fn = an_fuzz_write(buf, tmpl_len + size, ".match");
        free(buf);
    }
    if (!fn) return 0;
    matchfile* m = matchfile_open(fn);
    if (m) {
        MatchObj* mo;
        int n = 0;
        while (n++ < 100 && (mo = matchfile_read_match(m)) != NULL)
            matchobj_compute_derived(mo);
        matchfile_close(m);
    }
    an_fuzz_done(fn);
    return 0;
}
