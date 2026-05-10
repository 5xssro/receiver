#ifndef RECEIVER_OTA_URLS_H
#define RECEIVER_OTA_URLS_H

/**
 * HTTPS URL na firmware.bin pre prijímač (LOLIN C3 Mini).
 *
 * Na GitHube vytvor zodpovedajúce Releases (tagy) a ako prílohu daj súbor s presným názvom
 * v ceste (napr. firmware_lolin_c3_mini.bin). Vetva `test` v gite s tým nesúvisí — ide o tag/release.
 *
 * Príklad po nahratí prílohy k tagu `rx-stable`:
 *   https://github.com/TVOJ_USER/receiver/releases/download/rx-stable/firmware_lolin_c3_mini.bin
 */
#ifndef RX_OTA_URL_STABLE
#define RX_OTA_URL_STABLE "https://github.com/5xssro/receiver/releases/download/rx-stable/firmware_lolin_c3_mini.bin"
#endif
#ifndef RX_OTA_URL_TEST
#define RX_OTA_URL_TEST "https://github.com/5xssro/receiver/releases/download/rx-test/firmware_lolin_c3_mini.bin"
#endif

#endif
