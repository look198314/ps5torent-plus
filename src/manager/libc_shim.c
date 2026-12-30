/* ps5torent+: a few C functions that libarchive needs and that are not among the imports verified on a console
 * (scripts/allowed-imports.txt). Defined here so that the loader does not have to resolve them. Added by look198314.
 *
 * License: GPL-3.0-or-later (like Transmission). */
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <wchar.h>

int rmdir(char const* path)
{
    return remove(path); /* remove() of the system library removes an empty folder */
}

wchar_t* wcscpy(wchar_t* restrict to, wchar_t const* restrict from)
{
    wchar_t* out = to;
    while ((*out++ = *from++) != 0)
    {
    }
    return to;
}

wchar_t* wcschr(wchar_t const* s, wchar_t c)
{
    for (;; ++s)
    {
        if (*s == c)
        {
            return (wchar_t*)s;
        }
        if (*s == 0)
        {
            return NULL;
        }
    }
}

wchar_t* wmemmove(wchar_t* to, wchar_t const* from, size_t n)
{
    return (wchar_t*)memmove(to, from, n * sizeof(wchar_t));
}

/* Times stored in archives are not restored on the extracted files, so UTC is enough here. */
time_t mktime(struct tm* t)
{
    long long y = t->tm_year + 1900LL;
    long long m = t->tm_mon;
    y += m / 12;
    m %= 12;
    if (m < 0)
    {
        m += 12;
        --y;
    }
    ++m;
    y -= m <= 2;
    long long const era = (y >= 0 ? y : y - 399) / 400;
    long long const yoe = y - era * 400;
    long long const doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + t->tm_mday - 1;
    long long const days = era * 146097 + yoe * 365 + yoe / 4 - yoe / 100 + doy - 719468;
    return (time_t)(days * 86400 + t->tm_hour * 3600LL + t->tm_min * 60LL + t->tm_sec);
}

struct tm* localtime_s(time_t const* restrict when, struct tm* restrict out)
{
    struct tm const* const t = localtime(when);
    if (t == NULL)
    {
        return NULL;
    }
    *out = *t;
    return out;
}
