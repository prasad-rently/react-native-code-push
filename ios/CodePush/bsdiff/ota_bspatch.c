/*-
 * Library refactor of bspatch.c — applies a classic bsdiff "BSDIFF40" patch.
 *
 * Original: Copyright 2003-2005 Colin Percival (BSD-2-Clause). The algorithm is
 * unchanged; main() is converted into ota_bspatch() which returns an error code
 * instead of calling err()/errx() (which exit the process) — so a corrupt patch
 * never crashes the app, the caller just falls back to a full download.
 *
 * Original copyright notice:
 *   Copyright 2003-2005 Colin Percival. All rights reserved.
 *   Redistribution and use in source and binary forms, with or without
 *   modification, are permitted providing that the conditions of the
 *   BSD-2-Clause license are met. THE SOFTWARE IS PROVIDED "AS IS".
 */

#include <bzlib.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/types.h>

#include "ota_bspatch.h"

static off_t offtin(unsigned char *buf) {
  off_t y;
  y = buf[7] & 0x7F;
  y = y * 256; y += buf[6];
  y = y * 256; y += buf[5];
  y = y * 256; y += buf[4];
  y = y * 256; y += buf[3];
  y = y * 256; y += buf[2];
  y = y * 256; y += buf[1];
  y = y * 256; y += buf[0];
  if (buf[7] & 0x80) y = -y;
  return y;
}

int ota_bspatch(const char *oldpath, const char *newpath, const char *patchpath) {
  FILE *f = NULL, *cpf = NULL, *dpf = NULL, *epf = NULL;
  BZFILE *cpfbz2 = NULL, *dpfbz2 = NULL, *epfbz2 = NULL;
  int cbz2err = 0, dbz2err = 0, ebz2err = 0;
  int fd = -1;
  ssize_t oldsize = 0, newsize = 0;
  ssize_t bzctrllen, bzdatalen;
  unsigned char header[32], buf[8];
  unsigned char *old = NULL, *newp = NULL;
  off_t oldpos, newpos, ctrl[3], lenread, i;
  int rc = -1;

  /* Read header */
  if ((f = fopen(patchpath, "rb")) == NULL) goto cleanup;
  if (fread(header, 1, 32, f) < 32) goto cleanup;
  if (memcmp(header, "BSDIFF40", 8) != 0) goto cleanup;

  bzctrllen = (ssize_t)offtin(header + 8);
  bzdatalen = (ssize_t)offtin(header + 16);
  newsize = (ssize_t)offtin(header + 24);
  if (bzctrllen < 0 || bzdatalen < 0 || newsize < 0) goto cleanup;
  fclose(f); f = NULL;

  /* Open the three bzip2 streams at their offsets */
  if ((cpf = fopen(patchpath, "rb")) == NULL) goto cleanup;
  if (fseeko(cpf, 32, SEEK_SET)) goto cleanup;
  if ((cpfbz2 = BZ2_bzReadOpen(&cbz2err, cpf, 0, 0, NULL, 0)) == NULL) goto cleanup;
  if ((dpf = fopen(patchpath, "rb")) == NULL) goto cleanup;
  if (fseeko(dpf, 32 + bzctrllen, SEEK_SET)) goto cleanup;
  if ((dpfbz2 = BZ2_bzReadOpen(&dbz2err, dpf, 0, 0, NULL, 0)) == NULL) goto cleanup;
  if ((epf = fopen(patchpath, "rb")) == NULL) goto cleanup;
  if (fseeko(epf, 32 + bzctrllen + bzdatalen, SEEK_SET)) goto cleanup;
  if ((epfbz2 = BZ2_bzReadOpen(&ebz2err, epf, 0, 0, NULL, 0)) == NULL) goto cleanup;

  /* Read the old file into memory */
  if ((fd = open(oldpath, O_RDONLY, 0)) < 0) goto cleanup;
  if ((oldsize = lseek(fd, 0, SEEK_END)) == -1) goto cleanup;
  if ((old = malloc(oldsize + 1)) == NULL) goto cleanup;
  if (lseek(fd, 0, SEEK_SET) != 0) goto cleanup;
  if (read(fd, old, oldsize) != oldsize) goto cleanup;
  close(fd); fd = -1;
  if ((newp = malloc(newsize + 1)) == NULL) goto cleanup;

  oldpos = 0; newpos = 0;
  while (newpos < newsize) {
    /* Read control data */
    for (i = 0; i <= 2; i++) {
      lenread = BZ2_bzRead(&cbz2err, cpfbz2, buf, 8);
      if ((lenread < 8) || ((cbz2err != BZ_OK) && (cbz2err != BZ_STREAM_END))) goto cleanup;
      ctrl[i] = offtin(buf);
    }
    if (newpos + ctrl[0] > newsize) goto cleanup;

    /* Read diff string */
    lenread = BZ2_bzRead(&dbz2err, dpfbz2, newp + newpos, (int)ctrl[0]);
    if ((lenread < ctrl[0]) || ((dbz2err != BZ_OK) && (dbz2err != BZ_STREAM_END))) goto cleanup;

    /* Add old data to diff string */
    for (i = 0; i < ctrl[0]; i++)
      if ((oldpos + i >= 0) && (oldpos + i < oldsize))
        newp[newpos + i] += old[oldpos + i];

    newpos += ctrl[0]; oldpos += ctrl[0];
    if (newpos + ctrl[1] > newsize) goto cleanup;

    /* Read extra string */
    lenread = BZ2_bzRead(&ebz2err, epfbz2, newp + newpos, (int)ctrl[1]);
    if ((lenread < ctrl[1]) || ((ebz2err != BZ_OK) && (ebz2err != BZ_STREAM_END))) goto cleanup;

    newpos += ctrl[1]; oldpos += ctrl[2];
  }

  /* Write the new file */
  if ((fd = open(newpath, O_CREAT | O_TRUNC | O_WRONLY, 0666)) < 0) goto cleanup;
  if (write(fd, newp, newsize) != newsize) goto cleanup;
  close(fd); fd = -1;

  rc = 0; /* success */

cleanup:
  if (cpfbz2) BZ2_bzReadClose(&cbz2err, cpfbz2);
  if (dpfbz2) BZ2_bzReadClose(&dbz2err, dpfbz2);
  if (epfbz2) BZ2_bzReadClose(&ebz2err, epfbz2);
  if (cpf) fclose(cpf);
  if (dpf) fclose(dpf);
  if (epf) fclose(epf);
  if (f) fclose(f);
  if (fd >= 0) close(fd);
  if (old) free(old);
  if (newp) free(newp);
  return rc;
}
