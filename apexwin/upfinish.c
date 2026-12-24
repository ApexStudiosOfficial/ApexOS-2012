/*
 * upfinish.c - ApexOS 2012: the rest of an upgrade from the running ApexOS, after its restart
 *
 * The disc's SETUP.EXE, run from the release before, copies the files, writes the start-up files and leaves
 * \SystemRoot\UPFINISH.INI, then restarts the computer. The rest happens here, over the whole screen, the way
 * Windows 8's upgrade went (Stage= in the file says how far it's got, across the restarts):
 *
 *   Stage 1  the mark on black, the dots going round: "Getting devices ready" with its percentage (every system file
 *            read through), "Getting ready", and a restart
 *   Stage 2  "Applying PC settings", "Setting up a few more things", "Getting ready"; Settings (express settings);
 *            "Hi", "We're setting up your PC", and the colours drifting behind "Installing your apps", "Taking care of
 *            a few things", "Getting things ready", "Let's start"
 *
 * At the end the file goes, and the account is signed in: then the desktop.
 */
#include "shell.h"

#define STYLE 8                       /* 8: Windows 8 and 8.1's; 10: Windows 10's; 11: Windows 11's */
#define ACCENT RGB(70, 32, 130)
#define UPFINISH_INI L"\\SystemRoot\\UPFINISH.INI"
static SHWINDOW UpWin;
static int Stage, Part, Hot;
static ULONGLONG At;
static ULONG Permille;
static CHAR From[48];
static PAPXIMAGE Logo;
static BOOLEAN Acted;

/* what each part shows, and what it does */
enum { K_LOGO, K_UP10, K_WORK11, K_PAGE, K_BIG, K_CYCLE };
enum { A_NONE, A_FILES, A_SHORTCUTS };
typedef struct {
    UCHAR Kind, Act;
    USHORT Ms;                              /* how long; 0 = until the files are read (A_FILES) or a button (K_PAGE) */
    UCHAR PctFrom, PctTo;                   /* the percentage it counts through (both 0: none) */
    UCHAR Line;                             /* K_UP10: which of the three lines it's on */
    PCSTR Text, Text2, Button, Button2;
} UPPART;

#if STYLE == 8
static const UPPART Stage1[] = {
    { K_LOGO, A_FILES, 0, 0, 100, 0, "Getting devices ready", NULL, NULL, NULL },
    { K_LOGO, A_NONE, 4000, 0, 0, 0, "Getting ready", NULL, NULL, NULL },
};
static const UPPART Stage2[] = {
    { K_LOGO, A_SHORTCUTS, 9000, 0, 100, 0, "Applying PC settings", NULL, NULL, NULL },
    { K_LOGO, A_NONE, 7000, 0, 100, 0, "Setting up a few more things", NULL, NULL, NULL },
    { K_LOGO, A_NONE, 3000, 0, 0, 0, "Getting ready", NULL, NULL, NULL },
    { K_PAGE, A_NONE, 0, 0, 0, 0, "Settings", "Express settings\n\nYou can customize the following settings or use express settings. If you choose express settings, "
      "your PC will:\n\n- Automatically install important and recommended updates.\n- Help protect your PC from unsafe content.\n"
      "- Turn on sharing and connect to devices on this network.\n\nYou can change these settings later in PC settings.", "Use express settings", "Customize" },
    { K_BIG, A_NONE, 3500, 0, 0, 0, "Hi", NULL, NULL, NULL },
    { K_BIG, A_NONE, 4000, 0, 0, 0, "We're setting up your PC", NULL, NULL, NULL },
    { K_CYCLE, A_NONE, 4500, 0, 0, 0, "Installing your apps", "Don't turn off your PC", NULL, NULL },
    { K_CYCLE, A_NONE, 4500, 0, 0, 0, "Taking care of a few things", "Don't turn off your PC", NULL, NULL },
    { K_CYCLE, A_NONE, 4500, 0, 0, 0, "Getting things ready", "Don't turn off your PC", NULL, NULL },
    { K_CYCLE, A_NONE, 3000, 0, 0, 0, "Let's start", NULL, NULL, NULL },
};
static const UPPART Stage3[] = { { K_LOGO, A_NONE, 1000, 0, 0, 0, "Getting ready", NULL, NULL, NULL } };
#elif STYLE == 10
static const UPPART Stage1[] = {
    { K_UP10, A_FILES, 0, 0, 30, 0, NULL, NULL, NULL, NULL },
};
static const UPPART Stage2[] = {
    { K_UP10, A_SHORTCUTS, 14000, 30, 75, 1, NULL, NULL, NULL, NULL },
};
static const UPPART Stage3[] = {
    { K_UP10, A_NONE, 9000, 75, 100, 2, NULL, NULL, NULL, NULL },
    { K_LOGO, A_NONE, 4000, 0, 0, 0, "Getting ready", NULL, NULL, NULL },
    { K_BIG, A_NONE, 5000, 0, 0, 0, "Hi there, welcome back!", "We've updated your PC, and all your files are right where you left them.", NULL, NULL },
    { K_PAGE, A_NONE, 0, 0, 0, 0, "Get going fast", "Change these at any time. Select Use Express settings to:\n\n"
      "- Let apps use your location and send you notifications.\n- Turn on protection from malicious web content.\n"
      "- Automatically get updates and connect to suggested open hotspots.\n\nSelect Customize to change these settings now.", "Use Express settings", "Customize" },
    { K_PAGE, A_NONE, 0, 0, 0, 0, "New apps for the new ApexOS", "Here are some of the new apps in this release:\n\n"
      "- Photos: your pictures and videos in one place.\n- Apex Edge: the new way to browse the web.\n"
      "- Music and Movies & TV: your songs and videos.\n\nYou can choose different apps later in Settings.", "Next", "Let me choose my default apps" },
    { K_BIG, A_NONE, 3500, 0, 0, 0, "Hi", NULL, NULL, NULL },
    { K_CYCLE, A_NONE, 5000, 0, 0, 0, "We're setting things up for you", "This won't take long", NULL, NULL },
    { K_CYCLE, A_NONE, 3000, 0, 0, 0, "Let's start", NULL, NULL, NULL },
};
#else
static const UPPART Stage1[] = {
    { K_WORK11, A_FILES, 0, 0, 60, 0, "Working on updates", "Don't turn off your PC", NULL, NULL },
};
static const UPPART Stage2[] = {
    { K_WORK11, A_SHORTCUTS, 12000, 60, 100, 0, "Working on updates", "Don't turn off your PC", NULL, NULL },
};
static const UPPART Stage3[] = {
    { K_BIG, A_NONE, 3500, 0, 0, 0, "Hi", NULL, NULL, NULL },
    { K_BIG, A_NONE, 5000, 0, 0, 0, "This might take a few minutes", "Don't turn off your PC", NULL, NULL },
    { K_BIG, A_NONE, 3500, 0, 0, 0, "Getting things ready for you", "Don't turn off your PC", NULL, NULL },
};
#endif
static const UPPART *Parts(int S, ULONG *Count)
{
    if (S <= 1) { *Count = ARRAYSIZE(Stage1); return Stage1; }
    if (S == 2) { *Count = ARRAYSIZE(Stage2); return Stage2; }
    *Count = ARRAYSIZE(Stage3); return Stage3;
}
static int LastStage(VOID) { return STYLE == 8 ? 2 : 3; }

BOOLEAN UpFinishPending(VOID)
{
    HANDLE h;
    if (!NT_SUCCESS(ZwOpenFile(&h, UPFINISH_INI, FILE_NON_DIRECTORY_FILE))) return FALSE;
    ZwClose(h);
    return TRUE;
}

static VOID ReadIni(VOID)
{
    PCHAR d;
    ULONG n;
    Stage = 1;
    strcpy(From, "ApexOS");
    if (!NT_SUCCESS(IoReadWholeFile(UPFINISH_INI, (PVOID *)&d, &n))) return;
    for (ULONG k = 0; k + 6 < n; k++) {
        if (k && d[k - 1] != '\n') continue;
        if (!_strnicmp(d + k, "Stage=", 6)) Stage = d[k + 6] - '0';
        if (!_strnicmp(d + k, "From=", 5)) {
            ULONG m = 0;
            for (ULONG j = k + 5; j < n && d[j] != '\r' && d[j] != '\n' && m + 1 < sizeof(From); j++) From[m++] = d[j];
            From[m] = 0;
        }
    }
    ExFreePool(d);
}
int UpFinishStage(VOID) { ReadIni(); return Stage; }

static VOID WriteStage(int S)
{
    CHAR t[200];
    ULONG n = (ULONG)_snprintf(t, sizeof(t), "; ApexOS 2012 Setup: the upgrade finishes at the next start\r\n[Upgrade]\r\nFrom=%s\r\nStage=%d\r\n", From, S);
    IoWriteWholeFile(UPFINISH_INI, t, n);
}

VOID UpFinishDone(VOID)
{
    ZwDeleteFile(UPFINISH_INI);
    DbgPrint("Setup: the upgrade from %s to ApexOS 2012 is finished\n", From);
}

/* ------------------------------------------------------------ the files, read through */
typedef struct { WCHAR Rel[100]; } UPFILE;
static UPFILE *Files;
static ULONG Count, Done;
static VOID List(PCWSTR Rel, ULONG Depth)
{
    if (Depth > 3 || !Files) return;
    WCHAR dir[160];
    _snwprintf(dir, ARRAYSIZE(dir), Rel[0] ? L"\\SystemRoot\\%s" : L"\\SystemRoot", Rel);
    HANDLE h;
    if (!NT_SUCCESS(ZwOpenFile(&h, dir, FILE_DIRECTORY_FILE))) return;
    PUCHAR buf = ExAllocatePoolWithTag(NonPagedPool, 4096, 'nFpU');
    ULONG got;
    BOOLEAN restart = TRUE;
    while (buf && NT_SUCCESS(ZwQueryDirectoryFile(h, buf, 4096, FALSE, restart, &got))) {
        restart = FALSE;
        for (PFILE_DIRECTORY_INFORMATION d = (PVOID)buf;; d = (PVOID)((PUCHAR)d + d->NextEntryOffset)) {
            WCHAR name[64];
            ULONG n = MIN(d->FileNameLength / 2, 63u);
            memcpy(name, d->FileName, n * 2);
            name[n] = 0;
            if (wcscmp(name, L".") && wcscmp(name, L"..") && _wcsicmp(name, L"Restore") && Count < 1500) {
                WCHAR r[100];
                _snwprintf(r, ARRAYSIZE(r), Rel[0] ? L"%s\\%s" : L"%s%s", Rel, name);
                if (d->FileAttributes & FILE_ATTRIBUTE_DIRECTORY) List(r, Depth + 1);
                else wcscpy(Files[Count++].Rel, r);
            }
            if (!d->NextEntryOffset) break;
        }
    }
    if (buf) ExFreePool(buf);
    ZwClose(h);
}

/* ------------------------------------------------------------ drawing */
static const SHORT Sin5[72] = { 0, 87, 174, 259, 342, 423, 500, 574, 643, 707, 766, 819, 866, 906, 940, 966, 985, 996, 1000, 996, 985, 966,
    940, 906, 866, 819, 766, 707, 643, 574, 500, 423, 342, 259, 174, 87, 0, -87, -174, -259, -342, -423, -500, -574, -643, -707, -766,
    -819, -866, -906, -940, -966, -985, -996, -1000, -996, -985, -966, -940, -906, -866, -819, -766, -707, -643, -574, -500, -423,
    -342, -259, -174, -87 };
static LONG SinD(LONG d) { d %= 360; if (d < 0) d += 360; return Sin5[d / 5]; }
/* the ring of dots chasing round, quicker at the bottom */
static VOID Spinner(PSURFACE s, LONG Cx, LONG Cy, LONG R, LONG Dot, ULONG Ink)
{
    ULONG t = (ULONG)ShTicks() % 2600;
    for (int i = 0; i < 5; i++) {
        LONG ph = (LONG)t - i * 130;
        if (ph < 0) ph += 2600;
        if (ph > 2000) continue;
        LONG a = ph * 360 / 2000;
        a = a - 40 * SinD(a) / 1000;
        LONG x = Cx + R * SinD(a + 180) / 1000, y = Cy + R * SinD(a + 90) / 1000;
        GdiRoundRect(s, MakeRect(x - Dot / 2, y - Dot / 2, Dot, Dot), Dot / 2, Ink, Ink);
    }
}
static VOID Centered(PSURFACE s, PAPXFONT f, LONG Cx, LONG Baseline, PCSTR Text, ULONG Color)
{
    FontDraw(s, f, Cx - FontMeasure(f, Text) / 2, Baseline, Text, Color);
}
static ULONG Mix(ULONG A, ULONG B, ULONG T)          /* T 0..256 */
{
    ULONG r = (((A >> 16) & 255) * (256 - T) + ((B >> 16) & 255) * T) >> 8;
    ULONG g = (((A >> 8) & 255) * (256 - T) + ((B >> 8) & 255) * T) >> 8;
    ULONG b = ((A & 255) * (256 - T) + (B & 255) * T) >> 8;
    return RGB(r, g, b);
}
static RECT PageBtn(RECT c, int i) { return MakeRect(c.right - 240 - i * 250, c.bottom - 70, 220, 34); }   /* 0: the main one, on the right */

static ULONG Pct(const UPPART *p)
{
    return p->PctFrom + (p->PctTo - p->PctFrom) * MIN(Permille, 1000u) / 1000;
}

static VOID Paint(PSHWINDOW w, PSURFACE s, RECT c)
{
    UNREFERENCED_PARAMETER(w);
    ULONG n;
    const UPPART *ps = Parts(Stage, &n);
    const UPPART *p = &ps[MIN((ULONG)Part, n - 1)];
    LONG cx = (c.left + c.right) / 2, cy = (c.top + c.bottom) / 2;
    CHAR m[120];
    switch (p->Kind) {
    case K_LOGO:                                        /* the mark on black, the dots, and the words under them */
        GdiFillRect(s, c, RGB(0, 0, 0));
        if (Logo) GdiDrawImageScaled(s, Logo, MakeRect(cx - 48, cy - 150, 96, 96), 255);
        Spinner(s, cx, cy + 40, 20, 5, RGB(255, 255, 255));
        if (p->PctTo) _snprintf(m, sizeof(m), "%s %u%%", p->Text, Pct(p)); else strcpy(m, p->Text);
        Centered(s, Apxw.FontDisplay, cx, cy + 120, m, RGB(255, 255, 255));
        break;
    case K_UP10: {                                      /* Windows 10's "Upgrading Windows": the ring, the total, the three steps */
        GdiFillRect(s, c, ACCENT);
        Spinner(s, cx, cy - 110, 28, 6, RGB(255, 255, 255));
        _snprintf(m, sizeof(m), "Upgrading ApexOS %u%%", Pct(p));
        Centered(s, Apxw.FontDisplay, cx, cy - 30, m, RGB(255, 255, 255));
        Centered(s, Apxw.FontUi, cx, cy + 4, "Your PC will restart several times. This might take a while.", RGB(255, 255, 255));
        static PCSTR const lines[3] = { "Copying files", "Installing features and drivers", "Configuring settings" };
        for (int i = 0; i < 3; i++) {
            ULONG local = i == p->Line ? MIN(Permille, 1000u) / 10 : i < p->Line ? 100 : 0;
            _snprintf(m, sizeof(m), "%s %u%%", lines[i], local);
            FontDraw(s, i == p->Line ? Apxw.FontUiBold : Apxw.FontUi, c.left + 60, c.bottom - 110 + i * 24, m, i <= p->Line ? RGB(255, 255, 255) : RGB(170, 200, 230));
        }
        Centered(s, Apxw.FontUi, cx, c.bottom - 24, "Don't turn off your PC", RGB(255, 255, 255));
        break;
    }
    case K_WORK11:                                      /* Windows 11's "Working on updates" */
        GdiFillRect(s, c, ACCENT);
        Spinner(s, cx, cy - 50, 22, 5, RGB(255, 255, 255));
        _snprintf(m, sizeof(m), "%s %u%%", p->Text, Pct(p));
        Centered(s, Apxw.FontDisplay, cx, cy + 30, m, RGB(255, 255, 255));
        Centered(s, Apxw.FontUi, cx, cy + 60, p->Text2, RGB(255, 255, 255));
        break;
    case K_PAGE: {                                      /* a question, over the colour */
        GdiFillRect(s, c, ACCENT);
        FontDraw(s, Apxw.FontDisplay, c.left + 70, c.top + 90, p->Text, RGB(255, 255, 255));
        ShDrawWrapped(s, Apxw.FontUi, c.left + 70, c.top + 130, c.right - c.left - 140, p->Text2, RGB(255, 255, 255), 20);
        for (int i = 0; i < 2; i++) {
            PCSTR t = i ? p->Button2 : p->Button;
            if (!t) continue;
            RECT r = PageBtn(c, i);
            if (STYLE == 8 || i == 0) GdiFillRect(s, r, Hot == 1 + i ? RGB(255, 255, 255) : i == 0 ? RGB(240, 240, 240) : ACCENT);
            GdiRoundFrame(s, r, STYLE == 11 ? 4 : 0, RGB(255, 255, 255));
            LONG tw = FontMeasure(Apxw.FontUi, t);
            FontDraw(s, Apxw.FontUi, (r.left + r.right - tw) / 2, r.top + 22, t, i == 0 || Hot == 1 + i ? ACCENT : RGB(255, 255, 255));
        }
        break;
    }
    case K_BIG:
        GdiFillRect(s, c, STYLE == 11 ? RGB(0, 0, 0) : ACCENT);
        Centered(s, Apxw.FontDisplay, cx, cy, p->Text, RGB(255, 255, 255));
        if (p->Text2) Centered(s, Apxw.FontUi, cx, cy + 40, p->Text2, RGB(220, 230, 240));
        break;
    case K_CYCLE: {                                     /* the background drifting from colour to colour */
        static const ULONG cols[] = { RGB(70, 32, 130), RGB(0, 99, 177), RGB(0, 130, 114), RGB(180, 60, 40), RGB(150, 30, 110) };
        ULONG t = (ULONG)(ShTicks() / 8) % (ARRAYSIZE(cols) * 512);
        ULONG i = t / 512, f = t % 512;
        ULONG bg = f < 256 ? cols[i] : Mix(cols[i], cols[(i + 1) % ARRAYSIZE(cols)], f - 256);
        GdiFillRect(s, c, bg);
        Centered(s, Apxw.FontDisplay, cx, cy, p->Text, RGB(255, 255, 255));
        if (p->Text2) Centered(s, Apxw.FontUi, cx, cy + 40, p->Text2, RGB(255, 255, 255));
        break;
    }
    }
}

static const UPPART *Current(VOID) { ULONG n; const UPPART *ps = Parts(Stage, &n); return &ps[MIN((ULONG)Part, n - 1)]; }
static int HitTest(PSHWINDOW w, LONG x, LONG y, RECT c)
{
    UNREFERENCED_PARAMETER(w);
    const UPPART *p = Current();
    if (p->Kind != K_PAGE) return 0;
    for (int i = 0; i < 2; i++) { RECT r = PageBtn(c, i); if ((i ? p->Button2 : p->Button) && PtInRect(&r, x, y)) { Hot = 1 + i; return 1 + i; } }
    Hot = 0;
    return 0;
}
static VOID NextPart(VOID) { Part++; At = ShTicks(); Permille = 0; Acted = FALSE; Hot = 0; }
static VOID Click(PSHWINDOW w, int id, LONG x, LONG y, BOOLEAN Dbl)
{
    UNREFERENCED_PARAMETER(w); UNREFERENCED_PARAMETER(x); UNREFERENCED_PARAMETER(y); UNREFERENCED_PARAMETER(Dbl);
    if (id && Current()->Kind == K_PAGE) NextPart();      /* (Customize goes on with the same settings) */
}
static VOID Key(PSHWINDOW w, PKEY_EVENT k)
{
    UNREFERENCED_PARAMETER(w);
    if (!k->Up && k->Ch == '\n' && Current()->Kind == K_PAGE) NextPart();
}

static VOID Finish(PSHWINDOW w)
{
    UpFinishDone();
    ShSetPointerHidden(FALSE);
    ShSetFullScreen(w, FALSE);
    ShCloseWindow(w);
    ShFirstBootDone(TRUE);
    if (ShAccountCount) { ShLogonFinished(0);  }   /* signed straight in, the way an upgrade does */
}

static VOID Tick(PSHWINDOW w)
{
    ULONG n;
    const UPPART *ps = Parts(Stage, &n);
    if ((ULONG)Part >= n) return;
    const UPPART *p = &ps[Part];
    ShSetPointerHidden(p->Kind != K_PAGE);
    ULONG el = (ULONG)(ShTicks() - At);
    if (p->Act == A_SHORTCUTS && !Acted) { Acted = TRUE; ShMakeMissingShortcuts(); }
    BOOLEAN done = FALSE;
    if (p->Act == A_FILES) {                             /* every system file read through, a few a pass */
        if (!Files) { Files = ExAllocatePoolWithTag(NonPagedPool, sizeof(UPFILE) * 1500, 'nFpU'); Count = Done = 0; List(L"", 0); }
        for (int k = 0; k < 3 && Done < Count; k++, Done++) {
            WCHAR fp[140];
            _snwprintf(fp, ARRAYSIZE(fp), L"\\SystemRoot\\%s", Files[Done].Rel);
            HANDLE h;
            if (NT_SUCCESS(ZwOpenFile(&h, fp, FILE_NON_DIRECTORY_FILE))) ZwClose(h);
            KeSleepMs(10);
        }
        Permille = Count ? Done * 1000 / Count : 1000;
        done = Done >= Count;
    } else if (p->Kind != K_PAGE) {
        Permille = p->Ms ? MIN(el * 1000 / p->Ms, 1000u) : 1000;
        done = el >= p->Ms;
    }
    if (done) {
        if ((ULONG)Part + 1 < n) NextPart();
        else if (Stage < LastStage()) {                  /* on to the next stage, after a restart */
            Part = (int)n;
            WriteStage(Stage + 1);
            ShSetPointerHidden(FALSE);
            ShCloseWindow(w);
            ShExitWindows(TRUE);
            return;
        } else { Part = (int)n; Finish(w); return; }
    }
    ShInvalidateWindow(w);
    ShWantFrames();
}
static BOOLEAN QueryClose(PSHWINDOW w) { UNREFERENCED_PARAMETER(w); return TRUE; }

VOID UpFinishBegin(VOID)
{
    ReadIni();
    DbgPrint("Setup: finishing the upgrade from %s to ApexOS 2012, stage %d\n", From, Stage);
    Logo = Apxw.Logo ? Apxw.Logo : Apxw.Orb;
    Part = 0;
    At = ShTicks();
    Permille = 0;
    Acted = FALSE;
    SHWINDOW *w = &UpWin;
    w->Title = "ApexOS 2012 Setup";
    w->Rect = MakeRect(0, 0, Apxw.Width, Apxw.Height);
    w->Frameless = TRUE;
    w->FixedSize = TRUE;
    w->Dialog = TRUE;
    w->Quiet = TRUE;
    w->Paint = Paint;
    w->HitTest = HitTest;
    w->Click = Click;
    w->Key = Key;
    w->Tick = Tick;
    w->QueryClose = QueryClose;
    static BOOLEAN reg;
    if (!reg) { ShRegisterWindow(w); reg = TRUE; }
    ShOpenWindow(w);
    ShSetFullScreen(w, TRUE);
    ShBringToFront(w);
}
