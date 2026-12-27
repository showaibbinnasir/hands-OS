// What is inside a package, and checking that a download arrived in one piece.
#include "apps.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t u32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
bool app_id_ok(const char *id) { int n = strlen(id); if (n < 2 || n >= APP_ID) return false; for (; *id; id++) if (!((*id >= 'a' && *id <= 'z') || (*id >= '0' && *id <= '9'))) return false; return true; }
bool hap_find(const uint8_t *b, size_t n, const char *name, uint32_t *off, uint32_t *len)
{
    if (n < 8 || memcmp(b, "HAP1", 4)) return false;
    uint32_t k = u32(b + 4); if (k > 60 || 8 + k * 32 > n) return false;
    for (uint32_t i = 0; i < k; i++) { const uint8_t *e = b + 8 + i * 32; if (!strncmp((const char *)e, name, 24)) { *off = u32(e + 24); *len = u32(e + 28); return true; } }
    return false;
}
static void field(char *o, size_t max, const char *b, const char *e, const char *key)
{
    size_t k = strlen(key); o[0] = 0;
    for (const char *p = b; p < e;) { const char *l = memchr(p, '\n', e - p); if (!l) l = e; if ((size_t)(l - p) > k && !memcmp(p, key, k) && p[k] == '=') { size_t n = l - p - k - 1; if (n >= max) n = max - 1; memcpy(o, p + k + 1, n); o[n] = 0; return; } p = l + 1; }
}
bool hap_info(const uint8_t *b, size_t n, size_t whole, app_info_t *o)
{
    uint32_t f, l; memset(o, 0, sizeof *o);
    if (whole > APP_BIG || !hap_find(b, n, "info", &f, &l) || f > n || l > n - f) return false;
    uint32_t k = u32(b + 4); for (uint32_t i = 0; i < k; i++) { uint32_t a = u32(b + 8 + i * 32 + 24), c = u32(b + 8 + i * 32 + 28); if (a > whole || c > whole - a) return false; }      // everything it lists must be there
    const char *s = (const char *)b + f, *e = s + l; char t[12];
    field(o->id, sizeof o->id, s, e, "id"); field(o->name, sizeof o->name, s, e, "name"); field(o->line, sizeof o->line, s, e, "line"); field(o->ver, sizeof o->ver, s, e, "version"); field(o->maker, sizeof o->maker, s, e, "maker");
    field(t, sizeof t, s, e, "kind"); o->game = !strcmp(t, "game"); field(t, sizeof t, s, e, "api"); o->api = atoi(t); field(t, sizeof t, s, e, "c1"); o->c1 = strtoul(t, NULL, 16); field(t, sizeof t, s, e, "c2"); o->c2 = strtoul(t, NULL, 16);
    return app_id_ok(o->id) && o->name[0] && o->api > 0;
}
bool ver_newer(const char *a, const char *b)
{
    int x[3] = { 0 }, y[3] = { 0 }; sscanf(a, "%d.%d.%d", x, x + 1, x + 2); sscanf(b, "%d.%d.%d", y, y + 1, y + 2);
    for (int i = 0; i < 3; i++) if (x[i] != y[i]) return x[i] > y[i];
    return false;
}
/* SHA-256, FIPS 180-4 */
#define R(x, n) ((x) >> (n) | (x) << (32 - (n)))
static void block(uint32_t *h, const uint8_t *p)
{
    static const uint32_t K[64] = {
        0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, 0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
        0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, 0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
        0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, 0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
        0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, 0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2 };
    uint32_t w[64], s[8]; for (int i = 0; i < 16; i++) w[i] = (uint32_t)p[i * 4] << 24 | p[i * 4 + 1] << 16 | p[i * 4 + 2] << 8 | p[i * 4 + 3];
    for (int i = 16; i < 64; i++) w[i] = w[i - 16] + w[i - 7] + (R(w[i - 15], 7) ^ R(w[i - 15], 18) ^ w[i - 15] >> 3) + (R(w[i - 2], 17) ^ R(w[i - 2], 19) ^ w[i - 2] >> 10);
    memcpy(s, h, 32);
    for (int i = 0; i < 64; i++) {
        uint32_t t = s[7] + (R(s[4], 6) ^ R(s[4], 11) ^ R(s[4], 25)) + ((s[4] & s[5]) ^ (~s[4] & s[6])) + K[i] + w[i], u = (R(s[0], 2) ^ R(s[0], 13) ^ R(s[0], 22)) + ((s[0] & s[1]) ^ (s[0] & s[2]) ^ (s[1] & s[2]));
        s[7] = s[6]; s[6] = s[5]; s[5] = s[4]; s[4] = s[3] + t; s[3] = s[2]; s[2] = s[1]; s[1] = s[0]; s[0] = t + u;
    }
    for (int i = 0; i < 8; i++) h[i] += s[i];
}
void sha256(const uint8_t *p, size_t n, uint8_t out[32])
{
    uint32_t h[8] = { 0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a, 0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19 }; uint64_t bits = (uint64_t)n * 8; uint8_t e[128] = { 0 };
    for (; n >= 64; n -= 64, p += 64) block(h, p);
    memcpy(e, p, n); e[n] = 0x80; int k = n < 56 ? 64 : 128; for (int i = 0; i < 8; i++) e[k - 1 - i] = bits >> (i * 8);
    block(h, e); if (k == 128) block(h, e + 64);
    for (int i = 0; i < 32; i++) out[i] = h[i / 4] >> (24 - i % 4 * 8);
}
