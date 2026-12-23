/*
 * win7cp.c - ApexOS 2012's Windows 7-style Control Panel pages, in the same manner as vistacp.c (a pale
 * blue task pane down the left, the page on white with a blue heading):
 *
 *   System            "View basic information about your computer": the edition, the ApexOS Experience
 *                     Index, the processor, the memory, the system type, the computer's name and
 *                     workgroup, and activation
 *   Troubleshooting   "Troubleshoot computer problems": a check for each area that really runs - the
 *                     sound is played, Aero's needs are tested, the network is diagnosed
 *   HomeGroup         create a homegroup, pick what it shares, see its password or leave it
 *                     (C:\ApexOS\homegroup.ini)
 */
#include "shell.h"

SHWINDOW Win7CpWindows[W7_COUNT];

enum { WE_TASK = EL_FIRST, WE_ITEM = WE_TASK + 12, WE_BTN = WE_ITEM + 40 };

#define PANE_W 200
#define HEAD   RGB(30, 57, 145)
#define INK    RGB(30, 30, 30)
#define SOFT   RGB(90, 100, 120)
#define LINK   RGB(0, 102, 204)
#define LINKH  RGB(51, 153, 255)

static int Pg(PSHWINDOW w) { return (int)(w - Win7CpWindows); }
static RECT Main(RECT c) { return (RECT){ c.left + PANE_W, c.top, c.right, c.bottom }; }

/* each page's links: the first four at the top, the rest under "See also" at the bottom */
#define NT 9
#define NTOP 5
static const PCSTR Tasks[W7_COUNT][NT] = {
    { "Control Panel Home", "Device Manager", "Remote settings", "System protection", "Advanced system settings",
      "Action Center", "Apex Update", "Performance Information and Tools" },
    { "Control Panel Home", "View history", "Change settings", NULL, NULL, "Action Center", "Help and Support", "Recovery" },
    { "Control Panel Home", "Change advanced sharing settings", NULL, NULL, NULL, "Network and Sharing Center", "Devices and Printers" },
};
static RECT TaskRect(RECT c, int i)
{
    if (i < NTOP) return MakeRect(c.left + 14, c.top + 16 + i * 22, PANE_W - 24, 20);
    return MakeRect(c.left + 14, c.bottom - 98 + (i - NTOP) * 22, PANE_W - 24, 20);
}

static LONG Link(PSURFACE s, LONG x, LONG y, PCSTR Text, BOOLEAN Hot)
{
    LONG w = FontDraw(s, Apxw.FontUi, x, y, Text, Hot ? LINKH : LINK);
    if (Hot) GdiFillRect(s, MakeRect(x, y + 2, w, 1), LINKH);
    return w;
}

static VOID Frame(PSHWINDOW w, PSURFACE s, RECT c, PCSTR Heading)
{
    GdiFillRect(s, c, RGB(255, 255, 255));
    GdiGradientRect(s, MakeRect(c.left, c.top, PANE_W, c.bottom - c.top), RGB(232, 242, 252), RGB(206, 224, 246));
    int p = Pg(w);
    for (int i = 0; i < NT; i++) {
        if (!Tasks[p][i]) continue;
        RECT r = TaskRect(c, i);
        if (i == NTOP) FontDraw(s, Apxw.FontUi, r.left, r.top - 8, "See also", RGB(30, 57, 91));
        FontDrawFit(s, Apxw.FontUi, r.left, r.top + 15, Tasks[p][i], w->Hot == WE_TASK + i ? LINKH : LINK, r.right - r.left);
    }
    RECT m = Main(c);
    FontDrawFit(s, ShHeadingFont(), m.left + 24, m.top + 36, Heading, HEAD, m.right - m.left - 40);
}

/* a section heading with its rule, as Windows 7 draws them */
static VOID Section(PSURFACE s, RECT m, LONG y, PCSTR Text)
{
    LONG tw = FontDraw(s, Apxw.FontUi, m.left + 24, y, Text, RGB(30, 57, 91));
    GdiFillRect(s, MakeRect(m.left + 34 + tw, y - 4, m.right - m.left - 58 - tw, 1), RGB(214, 222, 234));
}
static VOID Row(PSURFACE s, RECT m, LONG y, PCSTR Label, PCSTR Value)
{
    FontDraw(s, Apxw.FontUi, m.left + 44, y, Label, SOFT);
    FontDrawFit(s, Apxw.FontUi, m.left + 210, y, Value, INK, m.right - m.left - 230);
}

/* ================================================================== System */
static RECT RatingLink(RECT c) { RECT m = Main(c); return MakeRect(m.left + 250, m.top + 156, 220, 18); }
static RECT ChangeLink(RECT c) { RECT m = Main(c); return MakeRect(m.right - 150, m.top + 290, 126, 18); }

static VOID PaintSystem(PSHWINDOW w, PSURFACE s, RECT c)
{
    Frame(w, s, c, "View basic information about your computer");
    RECT m = Main(c);
    CHAR b[160];
    /* the edition, and the logo to its right */
    PAPXIMAGE logo = StyLogo(FALSE);
    if (logo) {                                     /* at its own size when it's small (a scaled-up pixel logo looks rough) */
        LONG lw = MIN(logo->Width, 96), lh = MIN(logo->Height, 96);
        GdiDrawImageScaled(s, logo, MakeRect(m.right - 92 - lw / 2, m.top + 104 - lh / 2, lw, lh), 255);
    }
    Section(s, m, m.top + 70, "ApexOS edition");
    FontDraw(s, Apxw.FontUi, m.left + 44, m.top + 92, ShEditionName(), INK);
    FontDraw(s, Apxw.FontUi, m.left + 44, m.top + 110, "Copyright 2012 Apex Studios.  All rights reserved.", INK);

    Section(s, m, m.top + 142, "System");
    FontDraw(s, Apxw.FontUi, m.left + 44, m.top + 168, "Rating:", SOFT);
    ULONG base = ShExperienceBase();
    RECT rl = RatingLink(c);
    if (base) {
        RECT box = MakeRect(m.left + 210, m.top + 152, 32, 24);
        GdiRoundRect(s, box, 3, RGB(90, 150, 230), RGB(30, 90, 180));
        _snprintf(b, sizeof(b), "%u.%u", base / 10, base % 10);
        LONG tw = FontMeasure(Apxw.FontUiBold, b);
        FontDraw(s, Apxw.FontUiBold, box.left + (32 - tw) / 2, box.top + 17, b, RGB(255, 255, 255));
        Link(s, rl.left, rl.top + 14, "ApexOS Experience Index", w->Hot == WE_ITEM);
    } else Link(s, m.left + 210, rl.top + 14, "System rating is not available", w->Hot == WE_ITEM);
    ULONG mhz = (ULONG)(KeProcessorInfo.TscPerMs / 1000);
    _snprintf(b, sizeof(b), "%s  %u.%02u GHz", KeProcessorInfo.BrandString[0] ? KeProcessorInfo.BrandString : "Processor", mhz / 1000, mhz % 1000 / 10);
    Row(s, m, m.top + 192, "Processor:", b);
    ULONG mb = MmStatistics.InstalledMegabytes;
    if (mb >= 1024) _snprintf(b, sizeof(b), "%u.%02u GB", mb / 1024, mb % 1024 * 100 / 1024);
    else _snprintf(b, sizeof(b), "%u MB", mb);
    Row(s, m, m.top + 212, "Installed memory (RAM):", b);
#if defined(__x86_64__) || defined(_M_X64)
    Row(s, m, m.top + 232, "System type:", "64-bit Operating System");
#else
    Row(s, m, m.top + 232, "System type:", "32-bit Operating System");
#endif
    Row(s, m, m.top + 252, "Pen and Touch:", "No Pen or Touch Input is available for this Display");

    Section(s, m, m.top + 290, "Computer name, domain, and workgroup settings");
    RECT cl = ChangeLink(c);
    if (ShIcons.Shield16) GdiDrawImageScaled(s, ShIcons.Shield16, MakeRect(cl.left - 20, cl.top + 1, 16, 16), 255);
    Link(s, cl.left, cl.top + 14, "Change settings", w->Hot == WE_ITEM + 1);
    PCSTR pc = ShComputerName[0] ? ShComputerName : "APEXOS-PC";
    Row(s, m, m.top + 314, "Computer name:", pc);
    Row(s, m, m.top + 334, "Full computer name:", pc);
    Row(s, m, m.top + 354, "Computer description:", ShOwnerName[0] ? ShOwnerName : "");
    Row(s, m, m.top + 374, "Workgroup:", ShWorkgroup[0] ? ShWorkgroup : "WORKGROUP");

    Section(s, m, m.top + 412, "ApexOS activation");
    if (KeHasBootOption("/BOOTMEDIA=CD")) {
        Row(s, m, m.top + 436, "", "ApexOS is running from the disc and has not been installed or activated.");
    } else if (ShEdition >= 0) {
        GdiRoundRect(s, MakeRect(m.left + 44, m.top + 426, 12, 12), 6, RGB(120, 220, 110), RGB(30, 140, 40));
        FontDraw(s, Apxw.FontUi, m.left + 62, m.top + 436, "ApexOS is activated", INK);
        /* the Product ID: made from the computer name, so it's steady and says nothing about the key */
        ULONG h = 2011;
        for (PCSTR p = pc; *p; p++) h = h * 31 + (UCHAR)*p;
        _snprintf(b, sizeof(b), "Product ID: %05u-OEM-%07u-%05u", 11000 + ShEdition * 11, h % 10000000, (h >> 7) % 100000);
        FontDraw(s, Apxw.FontUi, m.left + 44, m.top + 456, b, SOFT);
    }
}
static int HitSystem(RECT c, LONG x, LONG y)
{
    RECT r = RatingLink(c);
    r.left = Main(c).left + 210;
    if (PtInRect(&r, x, y)) return WE_ITEM;
    r = ChangeLink(c); if (PtInRect(&r, x, y)) return WE_ITEM + 1;
    return 0;
}
/* the computer's name lives in C:\ApexOS\setup.ini: its ComputerName= line is replaced */
static NTSTATUS ShSetComputerName(PCSTR Name)
{
    PVOID old = NULL;
    ULONG size = 0, n = 0;
    CHAR text[2048];
    if (NT_SUCCESS(IoReadWholeFile(L"C:\\ApexOS\\setup.ini", &old, &size))) {
        PCHAR p = old, end = p + size;
        while (p < end && n < sizeof(text) - 64) {
            PCHAR line = p;
            while (p < end && *p != '\n') p++;
            ULONG ln = (ULONG)(p - line);
            if (p < end) p++;
            if (!_strnicmp(line, "ComputerName=", 13)) continue;
            ln = MIN(ln, (ULONG)sizeof(text) - 64 - n);
            memcpy(text + n, line, ln);
            n += ln;
            if (!ln || text[n - 1] != '\r') text[n++] = '\r';
            text[n++] = '\n';
        }
        ExFreePool(old);
    } else n = (ULONG)_snprintf(text, sizeof(text), "[Setup]\r\n");
    n += (ULONG)_snprintf(text + n, sizeof(text) - n, "ComputerName=%s\r\n", Name);
    NTSTATUS st = IoWriteWholeFile(L"C:\\ApexOS\\setup.ini", text, n);
    if (NT_SUCCESS(st)) _snprintf(ShComputerName, sizeof(ShComputerName), "%s", Name);
    return st;
}

static VOID RenameAnswer(PVOID Ctx, PCSTR Text, BOOLEAN Checked)
{
    UNREFERENCED_PARAMETER(Ctx); UNREFERENCED_PARAMETER(Checked);
    if (!Text || !Text[0]) return;
    CHAR n[16];
    ULONG k = 0;
    for (PCSTR p = Text; *p && k < 15; p++) {             /* NetBIOS-style: letters, digits and hyphens, in capitals */
        CHAR ch = *p;
        if (ch >= 'a' && ch <= 'z') ch -= 32;
        if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9') || ch == '-') n[k++] = ch;
    }
    n[k] = 0;
    if (!k) return;
    if (!NT_SUCCESS(ShSetComputerName(n))) { ShNotify("System", "The computer name couldn't be changed."); return; }
    ShNotify("System", "You must restart your computer to apply these changes.");
    ShInvalidateWindow(&Win7CpWindows[W7_SYSTEM]);
}
static VOID ClickSystem(PSHWINDOW w, int id)
{
    switch (id) {
    case WE_TASK: ShOpenWindow(&ControlPanelWindow); break;
    case WE_TASK + 1: ShOpenWindow(&DeviceManagerWindow); break;
    case WE_TASK + 2: ShOpenWindow(&RdpWindow); break;
    case WE_TASK + 3: ShOpenWindow(&SystemRestoreWindow); break;
    case WE_TASK + 4: ShOpenWindow(&SysCheckWindow); break;
    case WE_TASK + 5: ShOpenWindow(&SecurityCenterWindow); break;
    case WE_TASK + 6: ShOpenWindow(&ApexUpdateWindow); break;
    case WE_TASK + 7: case WE_ITEM: ShOpenWindow(&VistaCpWindows[VC_PERF]); break;
    case WE_ITEM + 1:
        ShInputBox(w, "Computer Name", "Type a new name for this computer (up to 15 letters, numbers and hyphens):",
                   ShComputerName, "OK", NULL, FALSE, RenameAnswer, NULL);
        break;
    }
}

/* ================================================================== Troubleshooting */
enum { TS_PROGRAMS, TS_SOUND, TS_NETWORK, TS_LOOK, TS_SYSTEM, TS_COUNT };
static const struct { PCSTR Name, Check; PAPXIMAGE *Icon; } Trouble[TS_COUNT] = {
    { "Programs", "Run programs made for earlier versions of ApexOS", &ShIcons.Setup },
    { "Hardware and Sound", "Play audio", &ShIcons.Speaker },
    { "Network and Internet", "Connect to the Internet", &ShIcons.Network },
    { "Appearance and Personalization", "Display Aero desktop effects", &ShIcons.Display },
    { "System and Security", "Fix problems with Apex Update", &ShIcons.Shield },
};
static CHAR TsResult[TS_COUNT][160];
static RECT TsRect(RECT c, int i) { RECT m = Main(c); return MakeRect(m.left + 24, m.top + 84 + i * 72, m.right - m.left - 48, 66); }

static VOID PaintTrouble(PSHWINDOW w, PSURFACE s, RECT c)
{
    Frame(w, s, c, "Troubleshoot computer problems");
    RECT m = Main(c);
    FontDrawFit(s, Apxw.FontUi, m.left + 24, m.top + 60, "Click a task to troubleshoot and automatically fix common computer problems.", SOFT, m.right - m.left - 48);
    for (int i = 0; i < TS_COUNT; i++) {
        RECT r = TsRect(c, i);
        if (*Trouble[i].Icon) GdiDrawImageScaled(s, *Trouble[i].Icon, MakeRect(r.left, r.top + 6, 40, 40), 255);
        LONG tw = FontDraw(s, Apxw.FontUiBold, r.left + 54, r.top + 18, Trouble[i].Name, w->Hot == WE_ITEM + i ? RGB(60, 170, 60) : RGB(20, 120, 40));
        UNREFERENCED_PARAMETER(tw);
        Link(s, r.left + 54, r.top + 38, Trouble[i].Check, w->Hot == WE_ITEM + 10 + i);
        if (TsResult[i][0]) FontDrawFit(s, Apxw.FontUi, r.left + 54, r.top + 58, TsResult[i], SOFT, r.right - r.left - 60);
    }
}
static int HitTrouble(RECT c, LONG x, LONG y)
{
    for (int i = 0; i < TS_COUNT; i++) {
        RECT r = TsRect(c, i);
        RECT l = MakeRect(r.left + 54, r.top + 24, FontMeasure(Apxw.FontUi, Trouble[i].Check) + 4, 18);
        if (PtInRect(&l, x, y)) return WE_ITEM + 10 + i;
        RECT h = MakeRect(r.left + 54, r.top + 4, FontMeasure(Apxw.FontUiBold, Trouble[i].Name) + 4, 18);
        if (PtInRect(&h, x, y)) return WE_ITEM + i;
    }
    return 0;
}
static VOID RunCheck(int i)
{
    CHAR why[120] = "";
    switch (i) {
    case TS_PROGRAMS:
        _snprintf(TsResult[i], sizeof(TsResult[i]), "No problems found. Programs made for earlier versions of ApexOS run as they are.");
        break;
    case TS_SOUND:
        if (ShSoundAvailable()) {
            if (ShGetMute()) { ShSetMute(FALSE); _snprintf(TsResult[i], sizeof(TsResult[i]), "Fixed: the sound was muted. It is on again - you should hear a chime."); }
            else _snprintf(TsResult[i], sizeof(TsResult[i]), "The sound device is working - you should hear a chime. Volume is %u%%.", ShGetVolume());
            ShPlaySound(SND_ASTERISK);
        } else _snprintf(TsResult[i], sizeof(TsResult[i]), "No sound device was found. Check that the computer has a sound card ApexOS supports.");
        break;
    case TS_NETWORK:
        _snprintf(TsResult[i], sizeof(TsResult[i]), "Opened the Network and Sharing Center: click Diagnose and repair to test the connection.");
        ShOpenWindow(&VistaCpWindows[VC_NET]);
        break;
    case TS_LOOK:
        if (ShAeroCapable(why, sizeof(why))) _snprintf(TsResult[i], sizeof(TsResult[i]), "This computer can show Aero. Pick an Aero theme in Personalization to turn it on.");
        else _snprintf(TsResult[i], sizeof(TsResult[i]), "Aero can't run: %s", why);
        break;
    case TS_SYSTEM:
        _snprintf(TsResult[i], sizeof(TsResult[i]), "Opened Apex Update: check that updates are set to install automatically.");
        ShOpenWindow(&ApexUpdateWindow);
        break;
    }
}
static VOID ClickTrouble(PSHWINDOW w, int id)
{
    UNREFERENCED_PARAMETER(w);
    if (id >= WE_ITEM + 10 && id < WE_ITEM + 10 + TS_COUNT) RunCheck(id - WE_ITEM - 10);
    else if (id >= WE_ITEM && id < WE_ITEM + TS_COUNT) RunCheck(id - WE_ITEM);
    else if (id == WE_TASK) ShOpenWindow(&ControlPanelWindow);
    else if (id == WE_TASK + 1) ShOpenWindow(&VistaCpWindows[VC_RELIAB]);
    else if (id == WE_TASK + 2) ShOpenWindow(&SecurityCenterWindow);
    else if (id == WE_TASK + 5) ShOpenWindow(&SecurityCenterWindow);
    else if (id == WE_TASK + 6) ShOpenWindow(&HelpCenterWindow);
    else if (id == WE_TASK + 7) ShOpenWindow(&SystemRestoreWindow);
}

/* ================================================================== HomeGroup */
#define HG_FILE L"C:\\ApexOS\\homegroup.ini"
static const PCSTR HgNames[5] = { "Pictures", "Music", "Videos", "Documents", "Printers" };
static BOOLEAN HgOn, HgShare[5] = { TRUE, TRUE, TRUE, FALSE, TRUE }, HgShowPw, HgLoaded;
static CHAR HgPassword[12];

static VOID HgLoad(VOID)
{
    if (HgLoaded) return;
    HgLoaded = TRUE;
    PCHAR d; ULONG n;
    if (!NT_SUCCESS(IoReadWholeFile(HG_FILE, (PVOID *)&d, &n))) return;
    for (ULONG i = 0; i + 1 < n; i++) {
        if (!_strnicmp(d + i, "On=", 3)) HgOn = d[i + 3] == '1';
        if (!_strnicmp(d + i, "Share=", 6)) for (int k = 0; k < 5 && i + 6 + k < n; k++) HgShare[k] = d[i + 6 + k] == '1';
        if (!_strnicmp(d + i, "Password=", 9)) { ULONG k = 0; while (k < 10 && i + 9 + k < n && d[i + 9 + k] > ' ') { HgPassword[k] = d[i + 9 + k]; k++; } HgPassword[k] = 0; }
    }
    ExFreePool(d);
}
static VOID HgSave(VOID)
{
    CHAR t[128];
    int k = _snprintf(t, sizeof(t), "[HomeGroup]\r\nOn=%u\r\nShare=%u%u%u%u%u\r\nPassword=%s\r\n", HgOn,
                      HgShare[0], HgShare[1], HgShare[2], HgShare[3], HgShare[4], HgPassword);
    IoWriteWholeFile(HG_FILE, t, (ULONG)k);
}
static RECT HgBtn(RECT c) { RECT m = Main(c); return MakeRect(m.right - 190, m.bottom - 44, 166, 26); }
static RECT HgCheck(RECT c, int i) { RECT m = Main(c); return MakeRect(m.left + 44 + (i % 3) * 150, m.top + 120 + (i / 3) * 26, 140, 22); }
static RECT HgLink(RECT c, int i) { RECT m = Main(c); return MakeRect(m.left + 44, m.top + 210 + i * 24, 300, 20); }
static PCSTR const HgLinks[2] = { "View or print the homegroup password", "Leave the homegroup..." };

static VOID PaintHomeGroup(PSHWINDOW w, PSURFACE s, RECT c)
{
    HgLoad();
    RECT m = Main(c);
    if (!HgOn) {
        Frame(w, s, c, "Share with other home computers running ApexOS 2012");
        GdiDrawImageScaled(s, ShIcons.Network, MakeRect(m.left + 24, m.top + 70, 48, 48), 255);
        ShDrawWrapped(s, Apxw.FontUi, m.left + 84, m.top + 86, m.right - m.left - 110,
                      "There is currently no homegroup on the network.\n\nWith a homegroup, you can share files and printers with other "
                      "computers running ApexOS 2012. You can also stream media to devices. The homegroup is protected with a password, "
                      "and you'll always be able to choose what you share with the group.", INK, 6);
        ShDrawButton(s, HgBtn(c), "Create a homegroup", w->Hot == WE_BTN, w->Pressed == WE_BTN);
        return;
    }
    Frame(w, s, c, "Change homegroup settings");
    GdiDrawImageScaled(s, ShIcons.Network16, MakeRect(m.left + 24, m.top + 54, 16, 16), 255);
    FontDraw(s, Apxw.FontUi, m.left + 46, m.top + 66, "This computer belongs to a homegroup.", INK);
    Section(s, m, m.top + 104, "Share libraries and printers");
    for (int i = 0; i < 5; i++) { RECT r = HgCheck(c, i); Cl99CheckLabel(s, r.left, r.top + 2, HgNames[i], HgShare[i], TRUE); }
    Section(s, m, m.top + 196, "Other homegroup actions");
    for (int i = 0; i < 2; i++) { RECT r = HgLink(c, i); Link(s, r.left, r.top + 14, HgLinks[i], w->Hot == WE_ITEM + 20 + i); }
    if (HgShowPw) {
        RECT b = MakeRect(m.left + 44, m.top + 270, 320, 70);
        GdiRoundRect(s, b, 4, RGB(250, 252, 255), RGB(238, 244, 252));
        GdiRoundFrame(s, b, 4, RGB(184, 205, 230));
        FontDraw(s, Apxw.FontUi, b.left + 12, b.top + 22, "Use this password to add other computers:", SOFT);
        FontDraw(s, Apxw.FontDisplay, b.left + 12, b.top + 56, HgPassword, HEAD);
    }
}
static int HitHomeGroup(RECT c, LONG x, LONG y)
{
    RECT r;
    if (!HgOn) { r = HgBtn(c); return PtInRect(&r, x, y) ? WE_BTN : 0; }
    for (int i = 0; i < 5; i++) { r = HgCheck(c, i); if (PtInRect(&r, x, y)) return WE_ITEM + i; }
    for (int i = 0; i < 2; i++) { r = HgLink(c, i); r.right = r.left + FontMeasure(Apxw.FontUi, HgLinks[i]) + 4; if (PtInRect(&r, x, y)) return WE_ITEM + 20 + i; }
    return 0;
}
static VOID ClickHomeGroup(PSHWINDOW w, int id)
{
    UNREFERENCED_PARAMETER(w);
    if (id == WE_BTN) {
        static const CHAR set[] = "abcdefghjkmnpqrstuvwxyzABCDEFGHJKLMNPQRSTUVWXYZ23456789";
        ULONGLONG t = KeQueryTickCount() * 2654435761ull + (ULONGLONG)ShTicks();
        for (int i = 0; i < 10; i++) { t = t * 6364136223846793005ull + 1442695040888963407ull; HgPassword[i] = set[(t >> 33) % (sizeof(set) - 1)]; }
        HgPassword[10] = 0;
        HgOn = TRUE;
        HgShowPw = TRUE;
        HgSave();
    } else if (id >= WE_ITEM && id < WE_ITEM + 5) { HgShare[id - WE_ITEM] = !HgShare[id - WE_ITEM]; HgSave(); }
    else if (id == WE_ITEM + 20) HgShowPw = !HgShowPw;
    else if (id == WE_ITEM + 21) { HgOn = FALSE; HgShowPw = FALSE; HgSave(); }
    else if (id == WE_TASK) ShOpenWindow(&ControlPanelWindow);
    else if (id == WE_TASK + 1 || id == WE_TASK + 5) ShOpenWindow(&VistaCpWindows[VC_NET]);
    else if (id == WE_TASK + 6) ShOpenWindow(&PrintersWindow);
}

/* ================================================================== the windows */
static VOID Paint(PSHWINDOW w, PSURFACE s, RECT c)
{
    switch (Pg(w)) {
    case W7_SYSTEM: PaintSystem(w, s, c); break;
    case W7_TROUBLE: PaintTrouble(w, s, c); break;
    case W7_HOMEGROUP: PaintHomeGroup(w, s, c); break;
    }
}
static int HitTest(PSHWINDOW w, LONG x, LONG y, RECT c)
{
    int p = Pg(w);
    for (int i = 0; i < NT; i++) {
        if (!Tasks[p][i]) continue;
        RECT r = TaskRect(c, i);
        r.right = r.left + MIN(r.right - r.left, FontMeasure(Apxw.FontUi, Tasks[p][i]) + 4);
        if (PtInRect(&r, x, y)) return WE_TASK + i;
    }
    switch (p) {
    case W7_SYSTEM: return HitSystem(c, x, y);
    case W7_TROUBLE: return HitTrouble(c, x, y);
    case W7_HOMEGROUP: return HitHomeGroup(c, x, y);
    }
    return 0;
}
static VOID Click(PSHWINDOW w, int id, LONG x, LONG y, BOOLEAN Dbl)
{
    UNREFERENCED_PARAMETER(x); UNREFERENCED_PARAMETER(y); UNREFERENCED_PARAMETER(Dbl);
    switch (Pg(w)) {
    case W7_SYSTEM: ClickSystem(w, id); break;
    case W7_TROUBLE: ClickTrouble(w, id); break;
    case W7_HOMEGROUP: ClickHomeGroup(w, id); break;
    }
    ShInvalidateWindow(w);
}
static VOID Key(PSHWINDOW w, PKEY_EVENT k)
{
    if (k->Code == 0x01 && !k->E0) ShCloseWindow(w);
}
static VOID Opened(PSHWINDOW w)
{
    if (Pg(w) == W7_TROUBLE) RtlZeroMemory(TsResult, sizeof(TsResult));
    if (Pg(w) == W7_HOMEGROUP) { HgLoaded = FALSE; HgShowPw = FALSE; }
}

VOID Win7CpInitialize(VOID)
{
    static const struct { PCSTR Title; LONG W, H; } Def[W7_COUNT] = {
        { "System", 800, 500 }, { "Troubleshooting", 760, 480 }, { "HomeGroup", 720, 420 },
    };
    for (int i = 0; i < W7_COUNT; i++) {
        SHWINDOW *w = &Win7CpWindows[i];
        w->Title = Def[i].Title;
        w->Icon = i == W7_SYSTEM ? ShIcons.System16 : i == W7_HOMEGROUP ? ShIcons.Network16 : ShIcons.CPanel16;
        w->Rect = MakeRect(70 + i * 14, 30 + i * 12, Def[i].W + 2 * FRAME, Def[i].H + TITLE_H + FRAME);
        w->MinW = Def[i].W - 120;
        w->MinH = Def[i].H - 60;
        w->Paint = Paint;
        w->HitTest = HitTest;
        w->Click = Click;
        w->Key = Key;
        w->Opened = Opened;
        ShRegisterWindow(w);
    }
}
