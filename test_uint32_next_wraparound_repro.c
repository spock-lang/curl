/*
 * Standalone regression test for uint32_t wraparound in Curl_uint32_spbset_next(),
 * Curl_uint32_bset_next(), and Curl_uint32_tbl_next() when last == UINT32_MAX.
 *
 * All three functions increment last (++last / last_key + 1) without checking
 * last == UINT32_MAX, wrapping to 0 and restarting iteration from the lowest
 * element instead of returning FALSE. For uint32_spbset (documented to hold
 * "any uint32_t value"), storing UINT32_MAX causes every standard
 * first()/next() loop to infinite-loop.
 */
#include "curl_setup.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "uint-bset.h"
#include "uint-spbset.h"
#include "uint-table.h"

curl_malloc_callback Curl_cmalloc = malloc;
curl_free_callback Curl_cfree = free;
curl_realloc_callback Curl_crealloc = realloc;
curl_strdup_callback Curl_cstrdup = strdup;
curl_calloc_callback Curl_ccalloc = calloc;

int main(void) {
    int failures = 0;

    /* 1. uint32_spbset containing UINT32_MAX must terminate iteration (no infinite loop) */
    {
        struct uint32_spbset s;
        Curl_uint32_spbset_init(&s);
        if (!Curl_uint32_spbset_add(&s, 1) || !Curl_uint32_spbset_add(&s, UINT32_MAX)) {
            fprintf(stderr, "FAIL spbset add\n");
            failures++;
        } else {
            uint32_t v = 0;
            int count = 0;
            for (bool ok = Curl_uint32_spbset_first(&s, &v);
                 ok && count < 10;
                 ok = Curl_uint32_spbset_next(&s, v, &v)) {
                count++;
            }
            if (count != 2) {
                fprintf(stderr, "FAIL spbset iteration with UINT32_MAX: visited %d entries (infinite loop!), want 2\n", count);
                failures++;
            }
            uint32_t nxt = 0;
            if (Curl_uint32_spbset_next(&s, UINT32_MAX, &nxt)) {
                fprintf(stderr, "FAIL spbset_next(UINT32_MAX): returned TRUE (%u), want FALSE\n", nxt);
                failures++;
            }
        }
        Curl_uint32_spbset_destroy(&s);
    }

    /* 2. uint32_bset_next(UINT32_MAX) must return FALSE */
    {
        struct uint32_bset b;
        Curl_uint32_bset_init(&b);
        if (Curl_uint32_bset_resize(&b, 64) != CURLE_OK || !Curl_uint32_bset_add(&b, 5)) {
            fprintf(stderr, "FAIL bset setup\n");
            failures++;
        } else {
            uint32_t nxt = 0;
            if (Curl_uint32_bset_next(&b, UINT32_MAX, &nxt)) {
                fprintf(stderr, "FAIL bset_next(UINT32_MAX): returned TRUE (%u), want FALSE\n", nxt);
                failures++;
            }
            /* Sanity: normal iteration works */
            if (!Curl_uint32_bset_first(&b, &nxt) || nxt != 5 || Curl_uint32_bset_next(&b, 5, &nxt)) {
                fprintf(stderr, "FAIL bset normal iteration\n");
                failures++;
            }
        }
        Curl_uint32_bset_destroy(&b);
    }

    /* 3. uint32_tbl_next(UINT32_MAX) must return FALSE */
    {
        struct uint32_tbl t;
        int dummy = 42;
        uint32_t k = 0;
        void *e = NULL;
        Curl_uint32_tbl_init(&t);
        if (Curl_uint32_tbl_resize(&t, 8) != CURLE_OK || !Curl_uint32_tbl_add(&t, &dummy, &k)) {
            fprintf(stderr, "FAIL tbl setup\n");
            failures++;
        } else {
            if (Curl_uint32_tbl_next(&t, UINT32_MAX, &k, &e)) {
                fprintf(stderr, "FAIL tbl_next(UINT32_MAX): returned TRUE (k=%u), want FALSE\n", k);
                failures++;
            }
            /* Sanity: normal iteration works */
            if (!Curl_uint32_tbl_first(&t, &k, &e) || e != &dummy || Curl_uint32_tbl_next(&t, k, &k, &e)) {
                fprintf(stderr, "FAIL tbl normal iteration\n");
                failures++;
            }
        }
        Curl_uint32_tbl_destroy(&t);
    }

    if (failures != 0) {
        fprintf(stderr, "TOTAL FAILURES: %d\n", failures);
        return 1;
    }
    printf("PASS: Curl_uint32_{spbset,bset,tbl}_next handle UINT32_MAX without wraparound\n");
    return 0;
}
