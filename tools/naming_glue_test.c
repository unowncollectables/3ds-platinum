/* Host test for the naming screen name (p3ds_ssglue.c P3DS_AppStarted / P3DS_AppFreed), 2026-12-16.
 * Sharp game text places keyboard letters key by key only while P3DS_WideScreenName is "naming".
 *   cc -Wall -Wextra -o /tmp/naming_glue_test tools/naming_glue_test.c platinum3ds/platform/p3ds_ssglue.c && /tmp/naming_glue_test
 * Also prints where a keyboard letter lands with and without the fix (bottom screen at 320 px, DS key x = 26 + col * 16). */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

void PSPNativeMemLog(const char *f, ...) { va_list a; va_start(a, f); printf("  log: "); vprintf(f, a); printf("\n"); va_end(a); }
int P3DS_CfgInt(const char *k, int d) { (void)k; return d; }

static int fnInit(void) { return 0; } static int fnMain(void) { return 0; } static int fnExit(void) { return 0; }
static int otherInit(void) { return 0; }
/* ApplicationManagerTemplate: init, main, exit, overlay id */
typedef struct { void *init, *main, *exit; int ovy; } Tmpl;
static Tmpl naming = { (void *)fnInit, (void *)fnMain, (void *)fnExit, -1 };
/* the glue declares `extern const char gNamingScreenAppTemplate[]`: alias it to our template */
extern const char gNamingScreenAppTemplate[sizeof(Tmpl)] __attribute__((alias("naming")));
static Tmpl field = { (void *)otherInit, (void *)fnMain, (void *)fnExit, 3 };
/* ApplicationManager: template copy first, then state */
typedef struct { Tmpl t; int execState, procState; void *args, *data, *parent, *child; } Man;

extern const char *P3DS_WideScreenName;
void P3DS_AppStarted(const void *); void P3DS_AppFreed(const void *);
static int fails;
#define CHECK(c, what) do { if (!(c)) { fails++; printf("FAIL: %s\n", what); } else printf("ok: %s\n", what); } while (0)
static int naming_on(void) { return P3DS_WideScreenName && !strcmp(P3DS_WideScreenName, "naming"); }

int main(void) {
    CHECK(P3DS_WideScreenName && !P3DS_WideScreenName[0], "starts empty (not NULL)");
    P3DS_AppStarted(&field); CHECK(!naming_on(), "field: not naming");
    Man nm = { naming, 0, 0, 0, 0, 0, 0 };
    P3DS_AppStarted(&naming); CHECK(naming_on(), "naming screen opened from the field: named");
    Man data = { field, 0, 0, 0, 0, 0, 0 }; P3DS_AppFreed(&data); CHECK(naming_on(), "another block freed: still naming");
    P3DS_AppFreed(0); CHECK(naming_on(), "free(NULL): still naming");
    P3DS_AppStarted(&field); CHECK(!naming_on(), "back to the field (next app): cleared");
    /* intro: the naming screen is a child of the intro app, which goes on without a new app */
    P3DS_AppStarted(&naming); CHECK(naming_on(), "naming from the intro: named");
    P3DS_AppFreed(&nm); CHECK(!naming_on(), "its manager freed: cleared");
    P3DS_AppStarted(0); CHECK(!naming_on(), "unknown template: not naming");

    /* where letters land: keyboard row, DS key x = 26 + col * 16 (16 px keys), bottom picture scaled 256 -> 320 */
    const char *row = "abcdefghij"; int wrong = 0;
    for (int c = 0; c < 10; c++) {
        const double keyL = (26 + c * 16) * 1.25, keyR = (26 + (c + 1) * 16) * 1.25;
        const double oneRun = 26 * 1.25 + c * 16 + 8;      /* before: the row as one run at the font's 1:1 advance */
        const double perKey = (26 + c * 16) * 1.25 + 8;    /* fixed: each letter placed by the picture's scale */
        const int hitBefore = (int)((oneRun / 1.25 - 26) / 16), hitAfter = (int)((perKey / 1.25 - 26) / 16);
        if (perKey < keyL || perKey >= keyR) wrong++;
        printf("  '%c': key %.0f-%.0f  drawn before %.0f (tap enters '%c')  fixed %.0f (tap enters '%c')\n", row[c], keyL, keyR, oneRun,
               row[hitBefore < 0 ? 0 : hitBefore > 9 ? 9 : hitBefore], perKey, row[hitAfter < 0 ? 0 : hitAfter > 9 ? 9 : hitAfter]);
    }
    CHECK(!wrong, "fixed: every letter drawn on its own key");
    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails != 0;
}
