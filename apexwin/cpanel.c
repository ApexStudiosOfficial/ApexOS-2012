/*
 * cpanel.c - Control Panel, as Apex97 had it: a plain white window with every applet as a large icon
 * and its name underneath, in rows. Click one to pick it (its description shows in the status bar),
 * double-click it or press Enter to open it; the arrow keys move between them, and typing a letter
 * jumps to the next applet starting with it. Each applet is a window of its own.
 *
 * ApexOS 2012: Windows 7's. Control Panel Home - "Adjust your computer's settings" - shows the eight
 * categories in two columns, each with its most-used tasks under it; a category's page lists its pages
 * beside a pane of all the categories. "View by" (top right) switches to Large icons or Small icons:
 * every page in alphabetical order, opened with one click.
 */
#include "shell.h"
#include "asp.h"


SHWINDOW ControlPanelWindow;

typedef struct _CPL_APPLET {
    PCSTR Name;
    PCSTR Description;
    PAPXIMAGE *Icon;
    PSHWINDOW Window;           /* opened with ShOpenWindow, or ... */
    VOID (*Open)(VOID);         /* ... this */
    int Feature;                /* FEAT_* this edition needs, or -1 */
} CPL_APPLET;

static VOID OpenSystem(VOID) { ShOpenWindow(&SysCheckWindow); }
static VOID OpenFolderOptions(VOID) { ExplorerFolderOptions(); }
static VOID OpenFonts(VOID) { FontsFolderOpen(); }

static VOID OpenDisplay(VOID) { DisplayOpenAt(0); }

/* Apex99: in alphabetical order, as Windows 2000's; the looks are in Display and Desktop Themes (Apex97's) */
static const CPL_APPLET Applets[] = {
    { "Add/Remove Hardware", "Add, remove and troubleshoot hardware", &ShIcons.Hardware, &AddHardwareWindow, NULL, -1 },
    { "Programs and Features", "Uninstall or change the programs on your computer", &ShIcons.Setup, &AppWizWindow, NULL, -1 },
    { "Administrative Tools", "Disk Management, Event Viewer, network tests, maintenance", &ShIcons.Admin, &AdminToolsWindow, NULL, FEAT_ADMIN_TOOLS },
    { "Apex Defender", "Antivirus: scans, real-time protection and quarantine", &ShIcons.Security, &SecurityWindow, NULL, -1 },
    { "Apex Firewall", "Which programs may be reached from the network", &ShIcons.Shield, &FirewallWindow, NULL, -1 },
    { "Action Center", "Review recent messages and resolve problems", &ShIcons.Shield, &SecurityCenterWindow, NULL, -1 },
    { "Apex Update", "Keep ApexOS 2012 up to date", &ShIcons.Network, &ApexUpdateWindow, NULL, -1 },
    { "Date and Time", "The date, the time and the time zone", &ShIcons.Clock, &DateTimeWindow, NULL, -1 },
    { "Display", "Wallpaper, screen saver, colors and screen area", &ShIcons.Display, NULL, OpenDisplay, -1 },
    { "Folder Options", "Hidden files, protected system files and the title bar's path", &ShIcons.FolderOpt, NULL, OpenFolderOptions, -1 },
    { "Fonts", "The fonts on this computer: OpenType, TrueType and the desktop's own", &ShIcons.Fonts, NULL, OpenFonts, -1 },
    { "Game Controllers", "Joysticks and gamepads, and testing them", &ShIcons.GameCtl, &GameCtlWindow, NULL, -1 },
    { "Keyboard", "Character repeat and the cursor blink rate", &ShIcons.Keyboard, &KeyboardPropsWindow, NULL, -1 },
    { "Log On Screen", "The Welcome screen or the Log On box", &ShIcons.Users, &LogonStyleWindow, NULL, -1 },
    { "Mouse", "Pointer speed, precision, buttons and double-click", &ShIcons.Mouse, &MousePropsWindow, NULL, -1 },
    { "Network and Dial-up Connections", "Your connection, IP address and adapter", &ShIcons.Network, &NetworkWindow, NULL, -1 },
    { "Devices and Printers", "The devices plugged into this computer, and its printers", &ShIcons.Printer, &PrintersWindow, NULL, -1 },
    { "Server Manager", "Roles: file sharing, the web server and remote administration", &ShIcons.Server, &ServerManagerWindow, NULL, FEAT_SERVER },
    { "Sound", "Sound schemes, event sounds and volume", &ShIcons.Speaker, &SoundsWindow, NULL, -1 },
    { "System", "View basic information about your computer", &ShIcons.System, &Win7CpWindows[W7_SYSTEM], NULL, -1 },
    { "System Restore", "Undo system changes with a restore point", &ShIcons.CPanel, &SystemRestoreWindow, NULL, -1 },
    { "Taskbar and Start Menu", "Auto-hide, location, the clock and the Start menu", &ShIcons.Taskbar, &TaskbarPropsWindow, NULL, -1 },
    { "User Accounts", "Accounts, passwords and pictures", &ShIcons.Users, &UserAccountsWindow, NULL, -1 },
    /* ApexOS 2012: Vista's new pages */
    { "Personalization", "Window colour, background, screen saver, sounds and the theme", &ShIcons.Display, &VistaPerWindow, NULL, -1 },
    { "Network and Sharing Center", "How this computer reaches the Internet, and what it shares", &ShIcons.Network, &VistaCpWindows[VC_NET], NULL, -1 },
    { "Ease of Access Center", "Make the computer easier to see, hear and use", &ShIcons.Ease, &VistaCpWindows[VC_EASE], NULL, -1 },
    { "Mobility Center", "Volume, battery, wireless and presentation settings", &ShIcons.Pc, &VistaCpWindows[VC_MOBILITY], NULL, -1 },
    { "Sync Center", "Keep your Documents in sync with a copy", &ShIcons.Copy, &VistaCpWindows[VC_SYNC], NULL, -1 },
    { "Performance Information and Tools", "Rate your computer: the ApexOS Experience Index", &ShIcons.System, &VistaCpWindows[VC_PERF], NULL, -1 },
    { "Reliability Monitor", "How stable this computer has been", &ShIcons.Events, &VistaCpWindows[VC_RELIAB], NULL, -1 },
    { "Backup and Restore", "Back up your files and restore them", &ShIcons.Hdd, &VistaCpWindows[VC_BACKUP], NULL, -1 },
    { "Parental Controls", "Time limits, games and programs for the children's accounts", &ShIcons.Users, &VistaCpWindows[VC_PARENTAL], NULL, -1 },
    { "Troubleshooting", "Find and fix common computer problems", &ShIcons.MbQuestion, &Win7CpWindows[W7_TROUBLE], NULL, -1 },
    { "HomeGroup", "Share files and printers with other home computers", &ShIcons.Network, &Win7CpWindows[W7_HOMEGROUP], NULL, -1 },
    { "System Information", "Your computer's hardware and software in detail", &ShIcons.System, NULL, OpenSystem, -1 },
    { "Getting Started", "Learn about ApexOS 2012 and set up your computer", &ShIcons.Pc, &WelcomeWindow, NULL, -1 },
};

/* ApexOS 2012: Windows 7's eight categories, the pages in each (by name), and the shortcuts Control Panel
   Home shows under each (a task, and the page it opens) */
#define PANE_W 224
static int ViewBy;                          /* 0 Category, 1 Large icons, 2 Small icons */
static int Category = -1;                   /* -1: Control Panel Home */
static const struct { PCSTR Name; PAPXIMAGE *Icon; PCSTR Applets[9]; PCSTR Sub[3][2]; } Cats[] = {
    { "System and Security", &ShIcons.Shield, { "Action Center", "Apex Firewall", "System", "Apex Update", "Backup and Restore", "Performance Information and Tools", "Troubleshooting", "Administrative Tools", "Apex Defender" },
      { { "Review your computer's status", "Action Center" }, { "Back up your computer", "Backup and Restore" }, { "Find and fix problems", "Troubleshooting" } } },
    { "Network and Internet", &ShIcons.Network, { "Network and Sharing Center", "HomeGroup", "Network and Dial-up Connections", "Sync Center" },
      { { "View network status and tasks", "Network and Sharing Center" }, { "Choose homegroup and sharing options", "HomeGroup" } } },
    { "Hardware and Sound", &ShIcons.Speaker, { "Devices and Printers", "Sound", "Mouse", "Keyboard", "Game Controllers", "Add/Remove Hardware", "Mobility Center" },
      { { "View devices and printers", "Devices and Printers" }, { "Add a device", "Add/Remove Hardware" } } },
    { "Programs", &ShIcons.Setup, { "Programs and Features" },
      { { "Uninstall a program", "Programs and Features" } } },
    { "User Accounts and Family Safety", &ShIcons.Users, { "User Accounts", "Parental Controls", "Log On Screen" },
      { { "Add or remove user accounts", "User Accounts" }, { "Set up parental controls for any user", "Parental Controls" } } },
    { "Appearance and Personalization", &ShIcons.Themes, { "Personalization", "Display", "Taskbar and Start Menu", "Folder Options", "Fonts" },
      { { "Change the theme", "Personalization" }, { "Change desktop background", "Personalization" }, { "Adjust screen resolution", "Display" } } },
    { "Clock, Language, and Region", &ShIcons.Clock, { "Date and Time", "Keyboard" },
      { { "Change date, time, or number formats", "Date and Time" }, { "Change keyboards or other input methods", "Keyboard" } } },
    { "Ease of Access", &ShIcons.Ease, { "Ease of Access Center" },
      { { "Let ApexOS suggest settings", "Ease of Access Center" }, { "Optimize visual display", "Ease of Access Center" } } },
};
#define CAT_COUNT ((int)ARRAYSIZE(Cats))

/* the applets this edition has (Home has no Administrative Tools; only Server has Server Manager) */
static int Vis[ARRAYSIZE(Applets)];
static int VisCount(VOID)
{
    int n = 0;
    for (int i = 0; i < (int)ARRAYSIZE(Applets); i++) if (Applets[i].Feature < 0 || ShEditionHas((ULONG)Applets[i].Feature)) Vis[n++] = i;
    for (int i = 1; i < n; i++)             /* in alphabetical order, as All Control Panel Items lists them */
        for (int j = i; j > 0 && _stricmp(Applets[Vis[j - 1]].Name, Applets[Vis[j]].Name) > 0; j--) { int t = Vis[j]; Vis[j] = Vis[j - 1]; Vis[j - 1] = t; }
    return n;
}
static int FindApplet(PCSTR Name) { int n = VisCount(); for (int i = 0; i < n; i++) if (!strcmp(Applets[Vis[i]].Name, Name)) return i; return -1; }

enum { EL_BLANK = EL_FIRST, EL_APPLET, EL_CAT = 200, EL_CATAPP = 240, EL_LINK = 280, EL_SUB = 300, EL_VIEWBY = 340, EL_HOME };
enum { CMD_VIEW = 1 };
static int Sel = -1;                        /* into Vis, in the icon views */
static LONG ScrollY;

#define WHITE  RGB(255, 255, 255)
#define HEAD   RGB(30, 57, 145)
#define GREENT RGB(20, 120, 40)
#define GREENH RGB(60, 170, 60)
#define LINKC  RGB(0, 102, 204)
#define LINKH  RGB(51, 153, 255)
#define TOP_H  64                           /* the heading and View by */

static int CatApplets(int Cat, int *Out)
{
    int n = 0;
    for (int k = 0; k < 9 && Cats[Cat].Applets[k]; k++) { int i = FindApplet(Cats[Cat].Applets[k]); if (i >= 0) Out[n++] = i; }
    return n;
}

/* ------------------------------------------------------------ layout */
static RECT ViewByRect(RECT c) { return MakeRect(c.right - 140, c.top + 22, 120, 20); }
/* Control Panel Home: two columns of four, as Windows 7 */
static RECT CatRect(RECT c, int i)
{
    LONG cw = (c.right - c.left - 60) / 2;
    return MakeRect(c.left + 30 + (i / 4) * cw, c.top + TOP_H + 10 + (i % 4) * 92, cw - 10, 88);
}
static RECT CatTitleRect(RECT c, int i) { RECT r = CatRect(c, i); return MakeRect(r.left + 58, r.top + 4, FontMeasure(Apxw.FontUiBold, Cats[i].Name) + 4, 20); }
static RECT CatSubRect(RECT c, int i, int k) { RECT r = CatRect(c, i); return MakeRect(r.left + 58, r.top + 26 + k * 18, FontMeasure(Apxw.FontUi, Cats[i].Sub[k][0]) + 4, 17); }
/* a category's own page: the categories down the pane, its pages on the right */
static RECT PaneLink(RECT c, int i) { return MakeRect(c.left + 14, c.top + 16 + (i + 1) * 24 + (i >= 0 ? 8 : 0), PANE_W - 24, 20); }
static RECT CatAppRect(RECT c, int i) { return MakeRect(c.left + PANE_W + 30, c.top + 70 + i * 64, c.right - c.left - PANE_W - 60, 60); }
/* the icon views: names beside the icons, in columns */
static LONG CellW(VOID) { return ViewBy == 1 ? 240 : 200; }
static LONG CellH(VOID) { return ViewBy == 1 ? 46 : 26; }
static RECT IconArea(RECT c) { return MakeRect(c.left, c.top + TOP_H, c.right - c.left, c.bottom - c.top - TOP_H); }
static int Columns(RECT a) { return (int)MAX(1, (a.right - a.left - 40) / CellW()); }
static RECT CellRect(RECT a, int i)
{
    int cols = Columns(a);
    return MakeRect(a.left + 24 + (i % cols) * CellW(), a.top + 8 + (i / cols) * CellH() - ScrollY, CellW() - 8, CellH() - 4);
}
static LONG ContentH(RECT a) { int cols = Columns(a), n = VisCount(); return 16 + ((n + cols - 1) / cols) * CellH(); }
static VOID ClampScroll(RECT c)
{
    RECT a = IconArea(c);
    ScrollY = CLAMP(ScrollY, 0, MAX(0, ContentH(a) - (a.bottom - a.top)));
}

/* ------------------------------------------------------------ painting */
static LONG LinkText(PSURFACE s, PAPXFONT f, LONG x, LONG y, PCSTR t, BOOLEAN Hot, ULONG Col, ULONG HotCol, LONG MaxW)
{
    LONG w = FontDrawFit(s, f, x, y, t, Hot ? HotCol : Col, MaxW);
    if (Hot) GdiFillRect(s, MakeRect(x, y + 2, w, 1), HotCol);
    return w;
}

static VOID PaintTop(PSHWINDOW w, PSURFACE s, RECT c)
{
    static PCSTR const views[3] = { "Category", "Large icons", "Small icons" };
    FontDraw(s, ShHeadingFont(), c.left + 30, c.top + 42, "Adjust your computer's settings", HEAD);
    RECT v = ViewByRect(c);
    FontDraw(s, Apxw.FontUi, v.left - 54, v.top + 14, "View by:", RGB(60, 60, 60));
    LONG tw = LinkText(s, Apxw.FontUi, v.left, v.top + 14, views[ViewBy], w->Hot == EL_VIEWBY, LINKC, LINKH, 100);
    /* the little arrow */
    for (int k = 0; k < 4; k++) GdiFillRect(s, MakeRect(v.left + tw + 6 + k, v.top + 7 + k, 7 - 2 * k, 1), w->Hot == EL_VIEWBY ? LINKH : LINKC);
}

static VOID PaintHome(PSHWINDOW w, PSURFACE s, RECT c)
{
    GdiFillRect(s, c, WHITE);
    PaintTop(w, s, c);
    for (int i = 0; i < CAT_COUNT; i++) {
        RECT r = CatRect(c, i);
        if (*Cats[i].Icon) GdiDrawImageScaled(s, *Cats[i].Icon, MakeRect(r.left, r.top + 2, 48, 48), 255);
        LinkText(s, Apxw.FontUiBold, r.left + 58, r.top + 18, Cats[i].Name, w->Hot == EL_CAT + i, GREENT, GREENH, r.right - r.left - 60);
        for (int k = 0; k < 3 && Cats[i].Sub[k][0]; k++) {
            if (FindApplet(Cats[i].Sub[k][1]) < 0) continue;
            RECT l = CatSubRect(c, i, k);
            LinkText(s, Apxw.FontUi, l.left, l.top + 13, Cats[i].Sub[k][0], w->Hot == EL_SUB + i * 3 + k, LINKC, LINKH, r.right - l.left);
        }
    }
}

static VOID PaintCategory(PSHWINDOW w, PSURFACE s, RECT c)
{
    GdiFillRect(s, c, WHITE);
    GdiGradientRect(s, MakeRect(c.left, c.top, PANE_W, c.bottom - c.top), RGB(232, 242, 252), RGB(206, 224, 246));
    RECT h = PaneLink(c, -1);
    LinkText(s, Apxw.FontUi, h.left, h.top + 14, "Control Panel Home", w->Hot == EL_HOME, LINKC, LINKH, h.right - h.left);
    for (int i = 0; i < CAT_COUNT; i++) {
        RECT r = PaneLink(c, i);
        if (i == Category) FontDrawFit(s, Apxw.FontUiBold, r.left, r.top + 14, Cats[i].Name, RGB(30, 30, 30), r.right - r.left);
        else LinkText(s, Apxw.FontUi, r.left, r.top + 14, Cats[i].Name, w->Hot == EL_LINK + i, LINKC, LINKH, r.right - r.left);
    }
    RECT m = MakeRect(c.left + PANE_W, c.top, c.right - c.left - PANE_W, c.bottom - c.top);
    FontDrawFit(s, ShHeadingFont(), m.left + 30, m.top + 42, Cats[Category].Name, HEAD, m.right - m.left - 40);
    int list[9], n = CatApplets(Category, list);
    for (int k = 0; k < n; k++) {
        RECT r = CatAppRect(c, k);
        const CPL_APPLET *ap = &Applets[Vis[list[k]]];
        if (*ap->Icon) GdiDrawImageScaled(s, *ap->Icon, MakeRect(r.left, r.top + 4, 40, 40), 255);
        LinkText(s, Apxw.FontUiBold, r.left + 54, r.top + 18, ap->Name, w->Hot == EL_CATAPP + k, GREENT, GREENH, r.right - r.left - 60);
        FontDrawFit(s, Apxw.FontUi, r.left + 54, r.top + 38, ap->Description, RGB(90, 100, 120), r.right - r.left - 60);
        GdiFillRect(s, MakeRect(r.left, r.bottom, r.right - r.left, 1), RGB(236, 240, 246));
    }
}

static VOID PaintIcons(PSHWINDOW w, PSURFACE s, RECT c)
{
    GdiFillRect(s, c, WHITE);
    PaintTop(w, s, c);
    ClampScroll(c);
    RECT a = IconArea(c), clip = s->Clip, ac;
    if (!IntersectRect(&ac, &clip, &a)) return;
    GdiSetClip(s, &ac);
    int n = VisCount();
    LONG isz = ViewBy == 1 ? 32 : 16;
    for (int i = 0; i < n; i++) {
        RECT r = CellRect(a, i);
        if (r.bottom < a.top || r.top > a.bottom) continue;
        const CPL_APPLET *ap = &Applets[Vis[i]];
        BOOLEAN hot = w->Hot == EL_APPLET + i, sel = Sel == i;
        if (hot || sel) GdiRoundRect(s, r, 3, sel ? RGB(204, 232, 255) : RGB(229, 243, 255), sel ? RGB(184, 220, 250) : RGB(214, 236, 255));
        if (*ap->Icon) GdiDrawImageScaled(s, *ap->Icon, MakeRect(r.left + 6, r.top + (r.bottom - r.top - isz) / 2, isz, isz), 255);
        FontDrawFit(s, Apxw.FontUi, r.left + isz + 14, r.top + (r.bottom - r.top) / 2 + 5, ap->Name, LINKC, r.right - r.left - isz - 18);
    }
    GdiSetClip(s, &clip);
}

static VOID Paint(PSHWINDOW w, PSURFACE s, RECT c)
{
    if (ViewBy) PaintIcons(w, s, c);
    else if (Category < 0) PaintHome(w, s, c);
    else PaintCategory(w, s, c);
}

/* ------------------------------------------------------------ input */
static int HitTest(PSHWINDOW w, LONG x, LONG y, RECT c)
{
    UNREFERENCED_PARAMETER(w);
    RECT r;
    if (ViewBy || Category < 0) { r = ViewByRect(c); if (PtInRect(&r, x, y)) return EL_VIEWBY; }
    if (ViewBy) {
        RECT a = IconArea(c);
        if (!PtInRect(&a, x, y)) return 0;
        int n = VisCount();
        for (int i = 0; i < n; i++) { r = CellRect(a, i); if (PtInRect(&r, x, y)) return EL_APPLET + i; }
        return EL_BLANK;
    }
    if (Category < 0) {
        for (int i = 0; i < CAT_COUNT; i++) {
            r = CatTitleRect(c, i); if (PtInRect(&r, x, y)) return EL_CAT + i;
            r = CatRect(c, i); r = MakeRect(r.left, r.top, 52, 52); if (PtInRect(&r, x, y)) return EL_CAT + i;
            for (int k = 0; k < 3 && Cats[i].Sub[k][0]; k++) { r = CatSubRect(c, i, k); if (PtInRect(&r, x, y)) return EL_SUB + i * 3 + k; }
        }
        return 0;
    }
    r = PaneLink(c, -1); r.right = r.left + FontMeasure(Apxw.FontUi, "Control Panel Home") + 4; if (PtInRect(&r, x, y)) return EL_HOME;
    for (int i = 0; i < CAT_COUNT; i++) { r = PaneLink(c, i); if (PtInRect(&r, x, y)) return EL_LINK + i; }
    int list[9], n = CatApplets(Category, list);
    for (int k = 0; k < n; k++) { r = CatAppRect(c, k); if (PtInRect(&r, x, y)) return EL_CATAPP + k; }
    return 0;
}

static VOID OpenApplet(int i)
{
    if (i < 0 || i >= VisCount()) return;
    const CPL_APPLET *a = &Applets[Vis[i]];
    if (a->Window) { ShOpenWindow(a->Window); ShBringToFront(a->Window); }
    else if (a->Open) a->Open();
}

static VOID MenuCommand(PSHWINDOW w, int Cmd)
{
    if (Cmd >= CMD_VIEW && Cmd < CMD_VIEW + 3) { ViewBy = Cmd - CMD_VIEW; Category = -1; Sel = -1; ScrollY = 0; ShInvalidateWindow(w); }
}

static VOID Click(PSHWINDOW w, int id, LONG x, LONG y, BOOLEAN Dbl)
{
    UNREFERENCED_PARAMETER(x); UNREFERENCED_PARAMETER(y);
    if (id == EL_VIEWBY) {
        static SH_MENU_ITEM m[3];
        static PCSTR const views[3] = { "Category", "Large icons", "Small icons" };
        for (int i = 0; i < 3; i++) m[i] = (SH_MENU_ITEM){ views[i], CMD_VIEW + i, FALSE, ViewBy == i, .Radio = TRUE };
        RECT r = ViewByRect(ShClientRect(w));
        ShShowPopupMenu(w, m, 3, r.left, r.bottom + 2);
        return;
    }
    if (id == EL_HOME) Category = -1;
    else if (id >= EL_CAT && id < EL_CAT + CAT_COUNT) {
        int c = id - EL_CAT, list[9], n = CatApplets(c, list);
        if (n == 1) OpenApplet(list[0]); else Category = c;
    }
    else if (id >= EL_LINK && id < EL_LINK + CAT_COUNT) Category = id - EL_LINK;
    else if (id >= EL_SUB && id < EL_SUB + 3 * CAT_COUNT) { int c = (id - EL_SUB) / 3, k = (id - EL_SUB) % 3; OpenApplet(FindApplet(Cats[c].Sub[k][1])); return; }
    else if (id >= EL_CATAPP && id < EL_CATAPP + 9) { int list[9], n = CatApplets(Category, list); if (id - EL_CATAPP < n) OpenApplet(list[id - EL_CATAPP]); return; }
    else if (id >= EL_APPLET && id < EL_APPLET + VisCount()) {
        Sel = id - EL_APPLET;
        OpenApplet(Sel);                            /* Windows 7's icon views open with one click */
        UNREFERENCED_PARAMETER(Dbl);
    } else if (id == EL_BLANK) Sel = -1;
    ShInvalidateWindow(w);
}

static VOID Wheel(PSHWINDOW w, LONG Delta)
{
    if (!ViewBy) return;
    LONG old = ScrollY;
    ScrollY -= Delta / 120 * CellH() * 2;
    ClampScroll(ShClientRect(w));
    if (old != ScrollY) ShInvalidateWindow(w);
}

static VOID Key(PSHWINDOW w, PKEY_EVENT k)
{
    if (!ViewBy) {                              /* Category: Esc or Backspace goes back home, then closes */
        if ((k->Code == 0x01 && !k->E0) || k->Code == 0x0E) {
            if (Category >= 0) { Category = -1; ShInvalidateWindow(w); }
            else if (k->Code == 0x01) ShCloseWindow(w);
        } else if (Category < 0 && k->Ch >= '1' && k->Ch <= '8') { Category = k->Ch - '1'; ShInvalidateWindow(w); }
        return;
    }
    RECT a = IconArea(ShClientRect(w));
    int n = VisCount(), cols = Columns(a);
    if (k->E0 && (k->Code == 0x48 || k->Code == 0x50 || k->Code == 0x4B || k->Code == 0x4D)) {
        int d = k->Code == 0x48 ? -cols : k->Code == 0x50 ? cols : k->Code == 0x4B ? -1 : 1;
        Sel = Sel < 0 ? 0 : CLAMP(Sel + d, 0, n - 1);
    } else if (k->Code == 0x1C) { OpenApplet(Sel); return; }
    else if (k->Code == 0x01 && !k->E0) { ShCloseWindow(w); return; }
    else if (k->Ch > ' ') {
        CHAR ch = k->Ch >= 'a' && k->Ch <= 'z' ? (CHAR)(k->Ch - 32) : k->Ch;
        for (int step = 1; step <= n; step++) {
            int i = ((Sel < 0 ? -1 : Sel) + step) % n;
            CHAR f = Applets[Vis[i]].Name[0];
            if (f >= 'a' && f <= 'z') f -= 32;
            if (f == ch) { Sel = i; break; }
        }
    } else return;
    if (Sel >= 0) {                             /* keep it in view */
        LONG save = ScrollY; ScrollY = 0;
        RECT r = CellRect(a, Sel);
        ScrollY = save;
        LONG top = r.top - a.top, hgt = a.bottom - a.top;
        if (top - 8 < ScrollY) ScrollY = top - 8;
        if (top + CellH() > ScrollY + hgt) ScrollY = top + CellH() - hgt;
        ClampScroll(ShClientRect(w));
    }
    ShInvalidateWindow(w);
}

static VOID Opened(PSHWINDOW w)
{
    UNREFERENCED_PARAMETER(w);
    ScrollY = 0;
    Sel = -1;
    Category = -1;
}

VOID ControlPanelInitialize(VOID)
{
    SHWINDOW *w = &ControlPanelWindow;
    w->Title = "Control Panel";
    w->Icon = ShIcons.CPanel16;
    w->Rect = MakeRect(60, 30, 800 + 2 * FRAME, 460 + TITLE_H + FRAME);
    w->MinW = 640;
    w->MinH = 400;
    w->Paint = Paint;
    w->HitTest = HitTest;
    w->Click = Click;
    w->Key = Key;
    w->Wheel = Wheel;
    w->Opened = Opened;
    w->MenuCommand = MenuCommand;
}
