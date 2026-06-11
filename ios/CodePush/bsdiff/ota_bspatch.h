/* ota_bspatch — apply a classic bsdiff (BSDIFF40) patch.
 * Library refactor of bspatch.c (Colin Percival, BSD-2-Clause) — see ota_bspatch.c.
 * Returns 0 on success, non-zero on any failure (never exits the process). */
#ifndef OTA_BSPATCH_H
#define OTA_BSPATCH_H

#ifdef __cplusplus
extern "C" {
#endif

int ota_bspatch(const char *oldpath, const char *newpath, const char *patchpath);

#ifdef __cplusplus
}
#endif

#endif /* OTA_BSPATCH_H */
