// Reads what Open-Meteo sends and turns weather codes into words, icons and scenes.
#include "wx.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { const char *a, *e; } sec_t;
static sec_t sec(const char *j, const char *k)              // "k":{ ... }
{
    char q[40]; snprintf(q, sizeof q, "\"%s\":{", k);
    const char *p = strstr(j, q), *e = p ? strchr(p, '}') : NULL;
    return e ? (sec_t){ p + strlen(q), e } : (sec_t){ 0 };
}
static const char *item(sec_t s, const char *k, int i)      // value of k, or entry i when it is a list
{
    if (!s.a) return NULL;
    char q[48]; snprintf(q, sizeof q, "\"%s\":", k);
    const char *p = strstr(s.a, q);
    if (!p || p >= s.e) return NULL;
    p += strlen(q);
    if (*p != '[') return i ? NULL : p;
    p++;
    while (i--) { while (p < s.e && *p != ',' && *p != ']') p++; if (p >= s.e || *p == ']') return NULL; p++; }
    return *p == ']' ? NULL : p;
}
static bool num(sec_t s, const char *k, int i, float *o)
{
    const char *p = item(s, k, i); char *e;
    if (!p) return false;
    float v = strtof(p, &e);
    if (e == p || !isfinite(v)) return false;               // "null"
    *o = v;
    return true;
}
static bool when(sec_t s, const char *k, int i, int *y, int *m, int *d, int *min)     // "2026-12-24T08:05"
{
    const char *p = item(s, k, i); int h = 0, mi = 0;
    if (!p || *p != '"' || sscanf(p + 1, "%4d-%2d-%2dT%2d:%2d", y, m, d, &h, &mi) < 3) return false;
    *min = h * 60 + mi;
    return true;
}
static int wday(int y, int m, int d) { static const int t[] = { 0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4 }; if (m < 3) y--; return m < 1 || m > 12 ? 0 : (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7; }
bool wx_parse(const char *j, wx_t *o)
{
    sec_t c = sec(j, "current"), h = sec(j, "hourly"), d = sec(j, "daily"); float v; int y, m, dd, mi, dates[WX_DAYS] = { 0 };
    if (!num(c, "temperature_2m", 0, &o->t) || !num(c, "weather_code", 0, &v)) return false;
    o->code = v; o->feels = o->t; o->hum = o->cloud = 0; o->wind = 0; o->day = 1; o->now = 0;
    num(c, "apparent_temperature", 0, &o->feels); num(c, "wind_speed_10m", 0, &o->wind);
    if (num(c, "relative_humidity_2m", 0, &v)) o->hum = v;
    if (num(c, "cloud_cover", 0, &v)) o->cloud = v;
    if (num(c, "is_day", 0, &v)) o->day = v > 0;
    if (when(c, "time", 0, &y, &m, &dd, &mi)) o->now = mi;
    for (o->nd = 0; o->nd < WX_DAYS; o->nd++) {
        wx_day_t *q = &o->days[o->nd]; int i = o->nd; memset(q, 0, sizeof *q); q->rise = q->set = -1;
        if (!when(d, "time", i, &y, &m, &dd, &mi) || !num(d, "temperature_2m_max", i, &q->hi) || !num(d, "temperature_2m_min", i, &q->lo) || !num(d, "weather_code", i, &v)) break;
        q->code = v; q->wday = wday(y, m, dd); dates[i] = dd;
        if (num(d, "precipitation_probability_max", i, &v)) q->rain = v;
        if (when(d, "sunrise", i, &y, &m, &dd, &mi) && mi) q->rise = mi;
        if (when(d, "sunset", i, &y, &m, &dd, &mi) && mi) q->set = mi;
    }
    for (o->nh = 0; o->nh < WX_HOURS; o->nh++) {
        wx_hour_t *q = &o->hour[o->nh]; int i = o->nh; memset(q, 0, sizeof *q);
        if (!when(h, "time", i, &y, &m, &dd, &mi) || !num(h, "temperature_2m", i, &q->t) || !num(h, "weather_code", i, &v)) break;
        q->code = v; q->hour = mi / 60; q->day = 1; if (num(h, "is_day", i, &v)) q->day = v > 0;
        for (int k = 0; k < o->nd; k++) if (dates[k] == dd) q->today = k;
    }
    o->have = true;
    return true;
}
static bool str(const char *a, const char *e, const char *k, char *o, size_t n)
{
    char q[24]; snprintf(q, sizeof q, "\"%s\":\"", k);
    const char *p = strstr(a, q); size_t i = 0;
    if (!p || p >= e) return false;
    for (p += strlen(q); p < e && *p != '"'; p++) { if (*p == '\\' && p + 1 < e) p++; if (i + 1 < n) o[i++] = *p; }
    while (i && (o[i - 1] & 0xC0) == 0x80 && i + 1 >= n) i--;      // don't end in the middle of a letter
    if (i && i + 1 >= n && (o[i - 1] & 0xC0) == 0xC0) i--;
    o[i] = 0;
    return i > 0;
}
int wx_parse_places(const char *j, wx_place_t *o, int max)
{
    const char *p = strstr(j, "\"results\":["); int n = 0;
    if (!p) return strstr(j, "generationtime_ms") ? 0 : -2;
    while (n < max && (p = strchr(p, '{'))) {
        const char *e = p; bool q = false;
        for (; *e && (q || *e != '}'); e++) { if (*e == '\\' && e[1]) e++; else if (*e == '"') q = !q; }
        if (!*e) break;
        sec_t s = { p, e }; char c[32] = "", a[32] = "";
        wx_place_t *w = &o[n]; memset(w, 0, sizeof *w);
        str(p, e, "country", c, sizeof c); str(p, e, "admin1", a, sizeof a);
        snprintf(w->region, sizeof w->region, "%s%s%s", a, a[0] && c[0] ? ", " : "", c);
        if (str(p, e, "name", w->name, sizeof w->name) && num(s, "latitude", 0, &w->lat) && num(s, "longitude", 0, &w->lon)) n++;
        p = e;
    }
    return n;
}
void wx_url(char *b, size_t n, const wx_place_t *p)
{
    snprintf(b, n, "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f&current=temperature_2m,apparent_temperature,relative_humidity_2m,is_day,weather_code,cloud_cover,wind_speed_10m"
        "&hourly=temperature_2m,weather_code,is_day&daily=weather_code,temperature_2m_max,temperature_2m_min,sunrise,sunset,precipitation_probability_max&timezone=auto&forecast_days=6&forecast_hours=24", p->lat, p->lon);
}
void wx_search_url(char *b, size_t n, const char *w)
{
    size_t i = snprintf(b, n, "https://geocoding-api.open-meteo.com/v1/search?count=8&language=en&format=json&name=");
    for (; *w && i + 4 < n; w++) { uint8_t c = *w; if ((c | 32) >= 'a' && (c | 32) <= 'z') b[i++] = c; else if (c >= '0' && c <= '9') b[i++] = c; else i += snprintf(b + i, n - i, "%%%02X", c); }
    b[i] = 0;
}
const char *wx_text(int c, bool day)
{
    if (c == 0) return day ? "Sunny" : "Clear night";
    if (c == 1) return day ? "Mostly sunny" : "Mostly clear";
    if (c == 2) return "Partly cloudy";
    if (c == 3) return "Cloudy";
    if (c <= 48) return "Fog";
    if (c <= 55) return "Drizzle";
    if (c <= 57 || c == 66 || c == 67) return "Freezing rain";
    if (c == 61) return "Light rain";
    if (c <= 63) return "Rain";
    if (c <= 65) return "Heavy rain";
    if (c == 71 || c == 77 || c == 85) return "Light snow";
    if (c == 73) return "Snow";
    if (c == 75 || c == 86) return "Heavy snow";
    if (c == 80 || c == 81) return "Showers";
    if (c == 82) return "Heavy showers";
    if (c == 95) return "Thunderstorm";
    return "Storm with hail";
}
int wx_icon(int c, bool day)
{
    if (c <= 1) return day ? 0 : 1;
    if (c == 2) return day ? 2 : 3;
    if (c == 3) return 4;
    if (c <= 48) return 5;
    if (c <= 55) return 6;
    if (c <= 57 || c == 66 || c == 67) return 9;
    if (c == 65 || c == 82) return 8;
    if (c >= 95) return 11;
    if ((c >= 71 && c <= 77) || c >= 85) return 10;
    return 7;
}
float wx_low_sun(int now, int rise, int set)
{
    if (rise < 0 || set < 0) return 0;
    float a = 1 - abs(now - rise - 15) / 60.f, b = 1 - abs(now - set + 15) / 60.f; if (b > a) a = b;
    return a < 0 ? 0 : a;
}
float wx_moon(time_t t) { double d = (t - 947182440.0) / 86400.0 / 29.530588853; d -= floor(d); return d; }     // days since the new moon of 6 January 2000
void wx_look(look_t *l, int c, bool day, int cloud, float wind, float low, float phase)
{
    memset(l, 0, sizeof *l);
    l->night = !day; l->phase = phase; l->low_sun = day ? low : 0; l->wind = wind < 4 ? .06f : wind > 50 ? 1 : wind / 50;
    if (c <= 1) { l->sky = SK_CLEAR; l->clouds = c ? .22f : 0; }
    else if (c == 2) { l->sky = SK_CLOUDS; l->clouds = .50f; }
    else if (c == 3) { l->sky = SK_CLOUDS; l->clouds = cloud >= 95 ? .95f : .82f; }
    else if (c <= 48) { l->sky = SK_FOG; l->fog = 1; l->clouds = .8f; }
    else if (c >= 95) { l->sky = SK_STORM; l->storm = 1; l->rain = 1; l->clouds = 1; if (l->wind < .4f) l->wind = .4f; }
    else if ((c >= 71 && c <= 77) || c == 85 || c == 86) { l->sky = SK_SNOW; l->clouds = 1; l->snow = c == 71 || c == 77 || c == 85 ? .5f : c == 73 ? .75f : 1; }
    else { l->sky = SK_RAIN; l->clouds = 1; l->rain = c <= 55 ? .3f : c == 61 || c == 80 ? .5f : c == 65 || c == 82 ? 1 : .75f; }
}
