#include <csa_common.h>
#include <cstdio>

#ifndef _WIN32

int64_t decimal_time(time_t seconds) {
    tm utc{};
    if (!gmtime_r(&seconds, &utc))
        return 0;
    return (utc.tm_year + 1900) * 10000000000LL + (utc.tm_mon + 1) * 100000000LL +
           utc.tm_mday * 1000000 + utc.tm_hour * 10000 + utc.tm_min * 100 + utc.tm_sec;
}

time_t unix_time(int64_t date) {
    tm utc{};
    utc.tm_year = date / 10000000000LL - 1900;
    utc.tm_mon = date / 100000000 % 100 - 1;
    utc.tm_mday = date / 1000000 % 100;
    utc.tm_hour = date / 10000 % 100;
    utc.tm_min = date / 100 % 100;
    utc.tm_sec = date % 100;
    return timegm(&utc);
}
#else
// Set the last-modified date of an open file handle
void setDate(HANDLE out, int64_t date) {
    if (date > 0) {
        SYSTEMTIME st;
        FILETIME ft;
        st.wYear = date / 10000000000LL % 10000;
        st.wMonth = date / 100000000 % 100;
        st.wDayOfWeek = 0; // ignored
        st.wDay = date / 1000000 % 100;
        st.wHour = date / 10000 % 100;
        st.wMinute = date / 100 % 100;
        st.wSecond = date % 100;
        st.wMilliseconds = 0;
        if (!SystemTimeToFileTime(&st, &ft) || !SetFileTime(out, NULL, NULL, &ft))
            fprintf(stderr, "SetFileTime error %d\n", int(GetLastError()));
    }
}

#endif
