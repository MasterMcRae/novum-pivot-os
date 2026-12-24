#include "../core.h"
#include "../ui_i18n.h"
#include <time.h>
#include <stdio.h>
#include <string.h>

static bool   s_override;
static struct tm s_tm;

static void now_tm(struct tm *out)
{
    if (s_override) { *out = s_tm; return; }
    time_t t = time(NULL);
    struct tm tmv;
    localtime_r(&t, &tmv);
    *out = tmv;
}

void np_time_hhmm(char *out, size_t n)
{
    struct tm t; now_tm(&t);
    snprintf(out, n, "%02d:%02d", t.tm_hour, t.tm_min);
}

void np_time_date(char *out, size_t n)
{
    static const char *WD[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
    static const char *MO[] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                               "JUL", "AUG", "SEP", "OCT", "NOV", "DEC"};
    struct tm t; now_tm(&t);
    int wd = t.tm_wday, mo = t.tm_mon;
    if (wd < 0 || wd > 6) wd = 0;
    if (mo < 0 || mo > 11) mo = 0;
    if (np_is_zh()) {
        static const char *ZW[] = {"日", "一", "二", "三", "四", "五", "六"};
        snprintf(out, n, "%d月%d日 周%s", mo + 1, t.tm_mday, ZW[wd]);
    } else {
        snprintf(out, n, "%s / %02d %s %d", WD[wd], t.tm_mday, MO[mo], t.tm_year + 1900);
    }
}

void np_time_ymd(int *y, int *m, int *d)
{
    struct tm t; now_tm(&t);
    if (y) *y = t.tm_year + 1900;
    if (m) *m = t.tm_mon + 1;
    if (d) *d = t.tm_mday;
}

void np_time_override(int y, int m, int d)
{
    if (!y) { s_override = false; return; }
    memset(&s_tm, 0, sizeof(s_tm));
    s_tm.tm_year = y - 1900;
    s_tm.tm_mon = m - 1;
    s_tm.tm_mday = d;
    s_tm.tm_hour = 9;
    s_tm.tm_min = 41;
    s_tm.tm_isdst = -1;
    mktime(&s_tm);              /* normalises tm_wday / tm_yday */
    s_override = true;
}

int np_cal_days(int y, int m)
{
    static const int md[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12) return 0;
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
    return md[m - 1];
}

int np_cal_first_wd(int y, int m)
{
    struct tm t;
    memset(&t, 0, sizeof(t));
    t.tm_year = y - 1900;
    t.tm_mon = m - 1;
    t.tm_mday = 1;
    t.tm_isdst = -1;
    mktime(&t);
    return (t.tm_wday + 6) % 7;
}
