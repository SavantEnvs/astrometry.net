# Known findings (upstream bugs, not harness faults)

## anqfits_readpix reads past EOF on a truncated image (`qfits-an/anqfits.c:1235`)
`readpix-truncated-image.fits` is a valid 48x48 BITPIX=-32 header whose pixel data is cut off at
4096 bytes. `anqfits_open()` accepts it; `anqfits_readpix()` mmaps the declared data range without
checking it against the file size and `memcpy`s each row, so the read runs past the end of the
mapping (SIGBUS / ASan BUS). Fix: in `anqfits_readpix()`, reject a request whose
`start + size` exceeds the file size (`fstat` before `mmap`).

## qfits_getkey_r reads before the card buffer (`qfits-an/qfits_card.c:238`)
A header card whose characters before `=` are all blanks (e.g. `        = 1`) makes the
backtracking loop `while (line[i]==' ' && i>=0) i--;` read `line[-1]` (stack-buffer-overflow via
`parse_header_block`). Fix: test `i>=0` before dereferencing: `while (i>=0 && line[i]==' ')`.
Reached by every target that opens a FITS file through `anqfits_open()`.
