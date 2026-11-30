#include "search.h"

/* Bad-character хүснэгт: байт бүрийн pattern дахь хамгийн баруун индекс,
 * байхгүй бол -1. Зүүнээс баруун тийш явахад сүүлийн бичлэг үлдэнэ.
 * Хугацаа O(256+m).
 */
void bm_build_rightmost(const unsigned char *pattern, size_t m,
                        ptrdiff_t right[256])
{
    for (size_t c = 0; c < 256; ++c)
        right[c] = -1;
    for (size_t j = 0; j < m; ++j)
        right[pattern[j]] = (ptrdiff_t)j;
}

/* Boyer-Moore (зөвхөн bad-character дүрэм).
 * Pattern-ийг баруунаас зүүн тийш харьцуулж, үл таарсан байтаар
 * max(1, j - right[c]) алхам шилжинэ. Бүтэн тааралтын дараа 1 алхам
 * шилжиж давхцсан олдцыг хадгална.
 * Бэлтгэл O(256+m), хамгийн муу хайлт O(n*m), нэмэлт санах ой O(256).
 */
int search_all(const unsigned char *text, size_t n,
               const unsigned char *pattern, size_t m,
               match_fn emit, void *context)
{
    if (m == 0 || pattern == NULL || emit == NULL || (n > 0 && text == NULL))
        return SEARCH_BAD_ARGUMENT;
    if (m > (size_t)PTRDIFF_MAX)
        return SEARCH_BAD_ARGUMENT;
    if (m > n)                      /* n - m-ийг тооцохоос өмнө */
        return SEARCH_OK;

    ptrdiff_t right[256];
    bm_build_rightmost(pattern, m, right);

    size_t last = n - m;            /* хамгийн сүүлийн эхлэх байрлал */
    size_t i = 0;
    for (;;) {
        ptrdiff_t skip = 0;
        for (ptrdiff_t j = (ptrdiff_t)m - 1; j >= 0; --j) {
            unsigned char c = text[i + (size_t)j];
            if (pattern[j] != c) {
                skip = j - right[c];   /* ptrdiff_t тул -1 зөв ажиллана */
                if (skip < 1)
                    skip = 1;
                break;
            }
        }
        if (skip == 0) {               /* бүтэн тааралт */
            if (emit(i, context) != 0)
                return SEARCH_OUTPUT_ERROR;
            skip = 1;
        }
        /* skip <= m тул i + skip <= n; халихгүй. */
        if ((size_t)skip > last - i)
            break;
        i += (size_t)skip;
    }
    return SEARCH_OK;
}
