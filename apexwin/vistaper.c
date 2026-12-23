/*
 * vistaper.c - ApexOS 2012's Personalization, like Windows 7's: "Change the visuals and sounds on your
 * computer". A gallery of themes - Aero Themes, then Basic and High Contrast Themes (and My Themes, the
 * ones made with Theme Creator) - where one click changes the background, the glass colour, the sounds
 * and the screen saver at once; under it, the four parts of the theme in use, each opening its own page.
 * Window Color is a page of its own: with Aero, the glass colours, transparency and the colour intensity;
 * otherwise the colour schemes, Aero greyed out with the reason when the computer can't show it.
 */
#include "shell.h"

SHWINDOW VistaPerWindow;

enum { VP_ITEM = EL_FIRST, VP_THEME = 1000, VP_BACK = VP_ITEM + 8, VP_SWATCH = VP_BACK + 1, VP_TRANSP = VP_SWATCH + 10, VP_SLIDER, VP_SCHEME,
       VP_OK = VP_SCHEME + 4, VP_CANCEL, VP_CLASSICLINK, VP_TASK };

static int Page;                          /* 0 the list, 1 Window Color */
static ULONG Chosen, SavedTheme;           /* Window Color: the theme picked, and the one before */
static ULONG SavedIntensity;
static BOOLEAN SavedTransp, Dirty;


/* ------------------------------------------------------------ layout */
#define PANE_W 190
static RECT Main(RECT c) { return (RECT){ c.left + PANE_W, c.top, c.right, c.bottom }; }
static RECT SwatchRect(RECT c, int i) { RECT m = Main(c); return MakeRect(m.left + 24 + i * 52, m.top + 84, 44, 44); }
static RECT TranspRect(RECT c) { RECT m = Main(c); return MakeRect(m.left + 24, m.top + 144, 200, 20); }
static RECT SliderRect(RECT c) { RECT m = Main(c); return MakeRect(m.left + 130, m.top + 174, 220, 22); }
static RECT SchemeRect(RECT c, int i) { RECT m = Main(c); return MakeRect(m.left + 24, m.top + 92 + i * 24, 320, 22); }
static RECT OkRect(RECT c) { return MakeRect(c.right - 172, c.bottom - 36, 75, 23); }
static RECT CancelRect(RECT c) { return MakeRect(c.right - 88, c.bottom - 36, 75, 23); }
static RECT ClassicLinkRect(RECT c) { RECT m = Main(c); return MakeRect(m.left + 24, m.top + 216, 330, 20); }
static RECT TaskRect(RECT c, int i) { return MakeRect(c.left + 14, c.top + (i < 4 ? 16 + i * 22 : c.bottom - c.top - 92 + (i - 4) * 22), PANE_W - 24, 20); }
#define NTASKS 7
static PCSTR const Tasks[NTASKS] = { "Control Panel Home", "Change desktop icons", "Change mouse pointers", "Change your account picture",
                                     "Display", "Taskbar and Start Menu", "Ease of Access Center" };

/* the gallery: sections of tiles, scrolled when My Themes makes it too long */
#define TILE_W 128
#define TILE_H 104
#define SEC_H 26
static RECT Gallery(RECT c) { RECT m = Main(c); return MakeRect(m.left + 20, m.top + 74, m.right - m.left - 40, m.bottom - m.top - 74 - 112); }
static RECT BottomItem(RECT c, int i) { RECT m = Main(c); LONG w = (m.right - m.left - 40) / 4; return MakeRect(m.left + 20 + i * w, m.bottom - 104, w - 4, 96); }
static LONG GalScroll;
static ULONG Focus = ~0u;
static PAPXIMAGE Thumbs[SH_THEME_COUNT];
static BOOLEAN ThumbsLoaded;

/* the sections and their themes, in order */
static int Section(ULONG t)         /* 0 My Themes, 1 Aero Themes, 2 Basic and High Contrast, -1 not shown */
{
    if (t >= SH_THEME_COUNT || !ShThemes[t].Name) return -1;
    if (ShThemes[t].Custom) return 0;
    if (t == 0 || t == SH_CLASSIC_THEME) return 2;
    if (ShThemes[t].Style == STYLE_AERO && !ShThemes[t].Basic && !ShThemes[t].Plus) return 1;
    return -1;
}
static int Listed(ULONG *Out, int *Sec)
{
    int n = 0;
    for (int sec = 0; sec < 3; sec++)
        for (ULONG t = 0; t < SH_THEME_COUNT; t++) if (Section(t) == sec) { Out[n] = t; Sec[n] = sec; n++; }
    return n;
}
static int PerRow(RECT g) { return (int)MAX(1, (g.right - g.left - 16) / TILE_W); }
/* where theme number k of the list goes (rect in gallery space, before scrolling) */
static RECT TileOf(RECT g, int k, const int *Sec, LONG *Heading)
{
    int per = PerRow(g);
    LONG y = g.top + 6;
    int col = 0, lastSec = -1;
    for (int i = 0; i <= k; i++) {
        if (Sec[i] != lastSec) { if (lastSec >= 0 && col) y += TILE_H; col = 0; if (i == k && Heading) *Heading = y; y += SEC_H; lastSec = Sec[i]; }
        else if (col == per) { y += TILE_H; col = 0; }
        if (i == k) break;
        col++;
    }
    return MakeRect(g.left + 8 + col * TILE_W, y - GalScroll, TILE_W - 8, TILE_H - 6);
}
static LONG GalleryHeight(RECT g)
{
    ULONG l[SH_THEME_COUNT]; int sec[SH_THEME_COUNT], n = Listed(l, sec);
    if (!n) return 0;
    LONG save = GalScroll; GalScroll = 0;
    RECT r = TileOf(g, n - 1, sec, NULL);
    GalScroll = save;
    return r.bottom - g.top + 10;
}
static VOID ClampGal(RECT c) { RECT g = Gallery(c); GalScroll = CLAMP(GalScroll, 0, MAX(0, GalleryHeight(g) - (g.bottom - g.top))); }

static VOID LoadThumbs(VOID)
{
    if (ThumbsLoaded) return;
    ThumbsLoaded = TRUE;
    for (ULONG i = 0; i < SH_THEME_COUNT; i++) {
        PVOID data;
        ULONG size;
        if (!ShThemes[i].Name || Thumbs[i]) continue;
        if (ShThemes[i].Custom) { Thumbs[i] = ShCustomThemeThumbnail(i, 160, 100); continue; }
        if (ShThemes[i].Thumbnail && NT_SUCCESS(IoReadWholeFile(ShThemes[i].Thumbnail, &data, &size))) {
            Thumbs[i] = ImgFromBuffer(data, size);
            if (!Thumbs[i]) ExFreePool(data);
        }
    }
}

static BOOLEAN IsGlass(ULONG t) { return t < SH_THEME_COUNT && ShThemes[t].Name && ShThemes[t].Style == STYLE_AERO && !ShThemes[t].Basic && !ShThemes[t].Custom; }
static int GlassCount(VOID) { int n = 0; for (ULONG t = 0; t < SH_THEME_COUNT && n < 10; t++) if (IsGlass(t)) n++; return n; }
static ULONG GlassTheme(int i) { for (ULONG t = 0; t < SH_THEME_COUNT; t++) if (IsGlass(t) && i-- == 0) return t; return SH_AERO_THEME; }

/* ------------------------------------------------------------ painting */
static VOID Link(PSURFACE s, LONG x, LONG y, PCSTR Text, BOOLEAN Hot, PAPXFONT F)
{
    LONG w = FontDraw(s, F, x, y, Text, Hot ? RGB(51, 153, 255) : RGB(0, 102, 204));
    if (Hot) GdiFillRect(s, MakeRect(x, y + 2, w, 1), RGB(51, 153, 255));
}

static LONG Wrap(PSURFACE s, LONG x, LONG y, LONG MaxW, PCSTR Text, ULONG Color)
{
    CHAR line[200];
    PCSTR p = Text;
    while (*p) {
        ULONG n = 0, lastSpace = 0;
        PCSTR lastP = NULL;
        while (*p && n < sizeof(line) - 1) {
            line[n++] = *p;
            line[n] = 0;
            if (*p == ' ') { lastSpace = n - 1; lastP = p; }
            if (FontMeasure(Apxw.FontUi, line) > MaxW && lastP) { n = lastSpace; line[n] = 0; p = lastP; break; }
            p++;
        }
        line[n] = 0;
        if (*p == ' ') p++;
        FontDraw(s, Apxw.FontUi, x, y, line, Color);
        y += 17;
    }
    return y;
}

static VOID Paint(PSHWINDOW w, PSURFACE s, RECT c)
{
    /* the Control Panel look: a pale blue pane on the left, white on the right */
    GdiGradientRect(s, MakeRect(c.left, c.top, PANE_W, c.bottom - c.top), RGB(232, 242, 252), RGB(206, 224, 246));
    for (int i = 0; i < NTASKS; i++) {
        RECT r = TaskRect(c, i);
        if (i == 4) FontDraw(s, Apxw.FontUi, r.left, r.top - 8, "See also", RGB(30, 57, 91));
        Link(s, r.left, r.top + 15, Tasks[i], w->Hot == VP_TASK + i, Apxw.FontUi);
    }
    RECT m = Main(c);
    GdiFillRect(s, m, RGB(255, 255, 255));
    ULONG ink = RGB(0, 0, 0), soft = RGB(90, 90, 90), head = RGB(30, 57, 145);
    if (Page == 0) {
        LoadThumbs();
        ClampGal(c);
        FontDrawFit(s, ShHeadingFont(), m.left + 24, m.top + 36, "Change the visuals and sounds on your computer", head, m.right - m.left - 40);
        FontDrawFit(s, Apxw.FontUi, m.left + 24, m.top + 60, "Click a theme to change the desktop background, window color, sounds, and screen saver all at once.", soft, m.right - m.left - 40);
        RECT g = Gallery(c), clip = s->Clip, gc;
        GdiFillRect(s, g, RGB(255, 255, 255));
        GdiRoundFrame(s, g, 0, RGB(214, 222, 234));
        RECT gi = InflateRectR(g, -1);
        if (IntersectRect(&gc, &clip, &gi)) {
            GdiSetClip(s, &gc);
            ULONG l[SH_THEME_COUNT]; int sec[SH_THEME_COUNT], n = Listed(l, sec);
            BOOLEAN capable = ShAeroCapable(NULL, 0);
            static PCSTR const secName[3] = { "My Themes", "Aero Themes", "Basic and High Contrast Themes" };
            for (int k = 0; k < n; k++) {
                LONG hy = -1;
                RECT r = TileOf(g, k, sec, &hy);
                if (hy >= 0 && (k == 0 || sec[k] != sec[k - 1])) {
                    int cnt = 0; for (int j = 0; j < n; j++) if (sec[j] == sec[k]) cnt++;
                    CHAR h[64]; _snprintf(h, sizeof(h), "%s (%d)", secName[sec[k]], cnt);
                    LONG y = hy - GalScroll + 18;
                    LONG tw = FontDraw(s, Apxw.FontUiBold, g.left + 10, y, h, RGB(30, 57, 91));
                    GdiFillRect(s, MakeRect(g.left + 18 + tw, y - 4, g.right - g.left - 30 - tw, 1), RGB(226, 230, 238));
                }
                if (r.bottom < g.top || r.top > g.bottom) continue;
                ULONG t = l[k];
                BOOLEAN on = ShSettings.Theme == t, hot = w->Hot == VP_THEME + (int)t, foc = Focus == t;
                BOOLEAN avail = sec[k] != 1 || capable;
                if (on || hot || foc) {
                    ULONG fill = on ? RGB(204, 232, 255) : RGB(229, 243, 255), edge = on ? RGB(122, 180, 230) : RGB(184, 214, 251);
                    GdiRoundRect(s, r, 4, edge, fill);
                }
                RECT img = MakeRect(r.left + 8, r.top + 6, TILE_W - 24, 66);
                if (Thumbs[t]) GdiDrawImageScaled(s, Thumbs[t], img, avail ? 255 : 110);
                else GdiFillRect(s, img, RGB(ShThemes[t].Tint[0], ShThemes[t].Tint[1], ShThemes[t].Tint[2]));
                /* the glass colour: a little bar along the picture's foot, as Windows 7 shows the taskbar */
                GdiFillRect(s, MakeRect(img.left, img.bottom - 8, img.right - img.left, 8),
                            ARGB(avail ? 200 : 90, ShThemes[t].Tint[0], ShThemes[t].Tint[1], ShThemes[t].Tint[2]));
                GdiRoundFrame(s, img, 0, RGB(160, 170, 190));
                LONG tw = FontMeasure(Apxw.FontUi, ShThemes[t].Name);
                FontDrawFit(s, Apxw.FontUi, r.left + MAX(4, (r.right - r.left - tw) / 2), r.top + 88, ShThemes[t].Name, avail ? ink : RGB(150, 150, 150), r.right - r.left - 8);
            }
            GdiSetClip(s, &clip);
        }
        /* the theme in use, in four parts */
        ULONG cur = ShSettings.Theme < SH_THEME_COUNT ? ShSettings.Theme : 0;
        const APX_THEME *th = &ShThemes[cur];
        PCSTR wall = th->Wallpaper ? NULL : "Solid color";
        CHAR wn[40] = "";
        if (th->Wallpaper) {
            PCWSTR p = th->Wallpaper, f = p;
            for (; *p; p++) if (*p == L'\\') f = p + 1;
            ULONG i = 0;
            for (; f[i] && f[i] != L'.' && i < sizeof(wn) - 1; i++) wn[i] = (CHAR)(i ? (f[i] >= 'A' && f[i] <= 'Z' ? f[i] + 32 : f[i]) : f[i]);
            wn[i] = 0;
            wall = wn;
        }
        static PCSTR const bt[4] = { "Desktop Background", "Window Color", "Sounds", "Screen Saver" };
        PCSTR sub[4] = { wall, th->Style == STYLE_AERO && !th->Basic ? "Custom" : th->Name, ShSoundSchemeName(), ShSaverKind < SS_COUNT ? ShSaverNames[ShSaverKind] : "None" };
        if (IsGlass(cur)) sub[1] = th->Name;
        GdiFillRect(s, MakeRect(m.left, BottomItem(c, 0).top - 8, m.right - m.left, 1), RGB(226, 230, 238));
        for (int i = 0; i < 4; i++) {
            RECT r = BottomItem(c, i);
            RECT pic = MakeRect(r.left + (r.right - r.left - 56) / 2, r.top + 4, 56, 44);
            if (i == 0) { if (Thumbs[cur]) GdiDrawImageScaled(s, Thumbs[cur], pic, 255); else GdiFillRect(s, pic, RGB(40, 90, 160)); GdiRoundFrame(s, pic, 0, RGB(160, 170, 190)); }
            else if (i == 1) {
                ULONG col = RGB(th->Tint[0], th->Tint[1], th->Tint[2]);
                GdiRoundRect(s, pic, 6, ShMix(col, RGB(255, 255, 255), 90), col);
                GdiFillRect(s, MakeRect(pic.left + 4, pic.top + 4, pic.right - pic.left - 8, 16), ARGB(90, 255, 255, 255));
            } else {
                PAPXIMAGE ic = i == 2 ? ShIcons.Speaker : ShIcons.Pc;
                if (ic) GdiDrawImageScaled(s, ic, MakeRect(pic.left + 6, pic.top, 44, 44), 255);
            }
            LONG tw = FontMeasure(Apxw.FontUi, bt[i]);
            Link(s, r.left + MAX(0, (r.right - r.left - tw) / 2), r.top + 66, bt[i], w->Hot == VP_ITEM + i, Apxw.FontUi);
            LONG sw = FontMeasure(Apxw.FontSmall, sub[i]);
            FontDrawFit(s, Apxw.FontSmall, r.left + MAX(0, (r.right - r.left - sw) / 2), r.top + 84, sub[i], soft, r.right - r.left);
        }
        return;
    }
    /* Window Color and Appearance */
    Link(s, m.left + 24, m.top + 24, "< Personalization", w->Hot == VP_BACK, Apxw.FontUi);
    BOOLEAN glass = IsGlass(Chosen);
    CHAR why[120];
    BOOLEAN capable = ShAeroCapable(why, sizeof(why));
    if (glass) {
        FontDraw(s, ShHeadingFont(), m.left + 24, m.top + 62, "Window Color and Appearance", head);
        FontDraw(s, Apxw.FontUi, m.left + 24, m.top + 78, "You can change the color of your windows, Start menu and taskbar. Pick one of the available colors:", ink);
        for (int i = 0; i < GlassCount(); i++) {
            RECT r = SwatchRect(c, i);
            ULONG t = GlassTheme(i);
            ULONG col = RGB(ShThemes[t].Tint[0], ShThemes[t].Tint[1], ShThemes[t].Tint[2]);
            GdiRoundRect(s, r, 6, ShMix(col, RGB(255, 255, 255), 90), col);
            GdiFillRect(s, MakeRect(r.left + 4, r.top + 4, r.right - r.left - 8, (r.bottom - r.top) / 2 - 4), ARGB(80, 255, 255, 255));
            GdiRoundFrame(s, InflateRectR(r, t == Chosen ? 2 : 0), 7, t == Chosen ? RGB(51, 153, 255) : RGB(160, 160, 160));
        }
        RECT tr = TranspRect(c);
        Cl99CheckLabel(s, tr.left, tr.top + 2, "Enable transparency", ShSettings.Transparency, TRUE);
        FontDraw(s, Apxw.FontUi, m.left + 24, m.top + 190, "Color intensity:", ink);
        Cl99Slider(s, SliderRect(c), ShSettings.Intensity, 100);
        RECT cl = ClassicLinkRect(c);
        Link(s, cl.left, cl.top + 15, "Open classic appearance properties for more color options", w->Hot == VP_CLASSICLINK, Apxw.FontUi);
    } else {
        FontDraw(s, ShHeadingFont(), m.left + 24, m.top + 62, "Appearance Settings", head);
        FontDraw(s, Apxw.FontUi, m.left + 24, m.top + 82, "Color scheme:", ink);
        static PCSTR const names[3] = { "ApexOS Aero", "ApexOS Basic", "ApexOS Classic" };
        ULONG themes[3] = { SH_AERO_THEME, 0, SH_CLASSIC_THEME };
        RECT box = MakeRect(m.left + 24, m.top + 90, 320, 3 * 24 + 4);
        Cl99Sunken(s, box, RGB(255, 255, 255));
        for (int i = 0; i < 3; i++) {
            RECT r = SchemeRect(c, i);
            BOOLEAN on = Chosen == themes[i] || (i == 0 && IsGlass(Chosen));
            BOOLEAN en = i != 0 || capable;
            if (on) GdiFillRect(s, MakeRect(r.left + 2, r.top + 2, r.right - r.left - 4, r.bottom - r.top - 2), RGB(51, 153, 255));
            FontDraw(s, Apxw.FontUi, r.left + 8, r.top + 17, names[i], on ? RGB(255, 255, 255) : en ? ink : RGB(160, 160, 160));
        }
        LONG y = box.bottom + 24;
        if (!capable) {
            GdiDrawImageScaled(s, ShIcons.MbInfo ? ShIcons.MbInfo : ShIcons.MbQuestion, MakeRect(m.left + 24, y - 12, 16, 16), 255);
            y = Wrap(s, m.left + 46, y, m.right - m.left - 80, "ApexOS Aero isn't available on this computer.", ink);
            Wrap(s, m.left + 46, y, m.right - m.left - 80, why, soft);
        } else Wrap(s, m.left + 24, y, m.right - m.left - 60,
                    "ApexOS Aero is available: choose it for glass windows, and to pick their colour.", soft);
    }
    ShDrawButton(s, OkRect(c), "OK", w->Hot == VP_OK, w->Pressed == VP_OK);
    ShDrawButton(s, CancelRect(c), "Cancel", w->Hot == VP_CANCEL, w->Pressed == VP_CANCEL);
}

/* ------------------------------------------------------------ input */
static int HitTest(PSHWINDOW w, LONG x, LONG y, RECT c)
{
    UNREFERENCED_PARAMETER(w);
    RECT r;
    for (int i = 0; i < NTASKS; i++) { r = TaskRect(c, i); r.right = r.left + FontMeasure(Apxw.FontUi, Tasks[i]) + 4; if (PtInRect(&r, x, y)) return VP_TASK + i; }
    if (Page == 0) {
        for (int i = 0; i < 4; i++) { r = BottomItem(c, i); if (PtInRect(&r, x, y)) return VP_ITEM + i; }
        RECT g = Gallery(c);
        if (!PtInRect(&g, x, y)) return 0;
        ULONG l[SH_THEME_COUNT]; int sec[SH_THEME_COUNT], n = Listed(l, sec);
        for (int k = 0; k < n; k++) { r = TileOf(g, k, sec, NULL); if (PtInRect(&r, x, y)) return VP_THEME + (int)l[k]; }
        return 0;
    }
    r = MakeRect(Main(c).left + 24, Main(c).top + 10, 120, 20); if (PtInRect(&r, x, y)) return VP_BACK;
    r = OkRect(c); if (PtInRect(&r, x, y)) return VP_OK;
    r = CancelRect(c); if (PtInRect(&r, x, y)) return VP_CANCEL;
    if (IsGlass(Chosen)) {
        for (int i = 0; i < GlassCount(); i++) { r = SwatchRect(c, i); if (PtInRect(&r, x, y)) return VP_SWATCH + i; }
        r = TranspRect(c); if (PtInRect(&r, x, y)) return VP_TRANSP;
        r = SliderRect(c); if (PtInRect(&r, x, y)) return VP_SLIDER;
        r = ClassicLinkRect(c); if (PtInRect(&r, x, y)) return VP_CLASSICLINK;
    } else for (int i = 0; i < 3; i++) { r = SchemeRect(c, i); if (PtInRect(&r, x, y)) return VP_SCHEME + i; }
    return 0;
}

static VOID Use(ULONG Theme)
{
    Chosen = Theme;
    Dirty = TRUE;
    ShApplyTheme(Theme, TRUE);                      /* shown at once; OK keeps it, Cancel goes back */
}

static VOID Back(BOOLEAN Keep)
{
    if (Dirty && !Keep) { ShApplyTheme(SavedTheme, TRUE); ShApplyGlass(SavedIntensity, SavedTransp); }
    if (Dirty && Keep) ShApplyThemeEx(Chosen);
    Dirty = FALSE;
    Page = 0;
}

static VOID OpenColor(VOID)
{
    if (IsGlass(ShSettings.Theme)) {                /* ApexOS 2012: the Metro update's flat Color and Appearance page */
        ShOpenWindow(&WindowColorWindow);
        ShBringToFront(&WindowColorWindow);
        return;
    }
    Page = 1;
    Chosen = SavedTheme = ShSettings.Theme;
    SavedIntensity = ShSettings.Intensity;
    SavedTransp = ShSettings.Transparency;
    Dirty = FALSE;
}

/* a theme in the gallery: everything at once, and kept */
static VOID PickTheme(PSHWINDOW w, ULONG t)
{
    if (Section(t) == 1 && !ShAeroCapable(NULL, 0)) {
        CHAR why[120];
        ShAeroCapable(why, sizeof(why));
        ShMessageBox(w, "Personalization", why[0] ? why : "Aero themes need a graphics adapter that can show glass.", MB_ICON_INFO, NULL, 0, 0, 0, NULL, NULL);
        return;
    }
    Focus = t;
    ShApplyThemeEx(t);
    ShInvalidateWindow(w);
}

static VOID Click(PSHWINDOW w, int id, LONG x, LONG y, BOOLEAN Dbl)
{
    UNREFERENCED_PARAMETER(y); UNREFERENCED_PARAMETER(Dbl);
    RECT c = ShClientRect(w);
    if (id >= VP_TASK && id < VP_TASK + NTASKS) {
        switch (id - VP_TASK) {
        case 0: ShOpenWindow(&ControlPanelWindow); ShBringToFront(&ControlPanelWindow); return;
        case 1: DisplayOpenAt(1); return;
        case 2: ShLaunch("main.cpl"); return;
        case 3: ShOpenWindow(&UserAccountsWindow); ShBringToFront(&UserAccountsWindow); return;
        case 4: DisplayOpenAt(4); return;
        case 5: ShOpenWindow(&TaskbarPropsWindow); ShBringToFront(&TaskbarPropsWindow); return;
        case 6: ShOpenWindow(&VistaCpWindows[VC_EASE]); ShBringToFront(&VistaCpWindows[VC_EASE]); return;
        }
    }
    if (id >= VP_THEME && id < VP_THEME + SH_THEME_COUNT) { PickTheme(w, (ULONG)(id - VP_THEME)); return; }
    if (id >= VP_ITEM && id < VP_ITEM + 4) {
        switch (id - VP_ITEM) {
        case 0: DisplayOpenAt(1); return;
        case 1: OpenColor(); break;
        case 2: ShLaunch("mmsys.cpl"); return;
        case 3: DisplayOpenAt(2); return;
        }
    } else if (id == VP_BACK) Back(FALSE);
    else if (id == VP_OK) Back(TRUE);
    else if (id == VP_CANCEL) Back(FALSE);
    else if (id >= VP_SWATCH && id < VP_SWATCH + 10) Use(GlassTheme(id - VP_SWATCH));
    else if (id == VP_TRANSP) { Dirty = TRUE; ShApplyGlass(ShSettings.Intensity, !ShSettings.Transparency); }
    else if (id == VP_SLIDER) { Dirty = TRUE; ShApplyGlass(Cl99SliderPos(SliderRect(c), x, 100), ShSettings.Transparency); }
    else if (id == VP_CLASSICLINK) { DisplayOpenAt(3); return; }
    else if (id >= VP_SCHEME && id < VP_SCHEME + 3) {
        int i = id - VP_SCHEME;
        if (i == 0 && !ShAeroCapable(NULL, 0)) { ShDing(); return; }
        Use(i == 0 ? SH_AERO_THEME : i == 1 ? 0 : SH_CLASSIC_THEME);
    }
    ShInvalidateWindow(w);
}

static VOID Key(PSHWINDOW w, PKEY_EVENT k)
{
    if (k->Code == 0x01 && !k->E0) { if (Page) Back(FALSE); else ShCloseWindow(w); }
    else if (k->Code == 0x1C && Page) Back(TRUE);
    else if (k->Code == 0x1C && !Page) { if (Focus < SH_THEME_COUNT && Focus != ShSettings.Theme) { PickTheme(w, Focus); return; } OpenColor(); }
    else if (!Page && k->E0 && (k->Code == 0x48 || k->Code == 0x50 || k->Code == 0x4B || k->Code == 0x4D)) {
        ULONG l[SH_THEME_COUNT]; int sec[SH_THEME_COUNT], n = Listed(l, sec), at = 0;
        ULONG f = Focus < SH_THEME_COUNT ? Focus : ShSettings.Theme;
        for (int i = 0; i < n; i++) if (l[i] == f) at = i;
        int per = PerRow(Gallery(ShClientRect(w)));
        at += k->Code == 0x4B ? -1 : k->Code == 0x4D ? 1 : k->Code == 0x48 ? -per : per;
        Focus = l[CLAMP(at, 0, n - 1)];
        /* keep it in view */
        RECT c = ShClientRect(w), g = Gallery(c);
        for (int i = 0; i < n; i++) if (l[i] == Focus) {
            RECT r = TileOf(g, i, sec, NULL);
            if (r.top < g.top) GalScroll -= g.top - r.top + 30;
            if (r.bottom > g.bottom) GalScroll += r.bottom - g.bottom + 6;
        }
        ClampGal(c);
    }
    else if (Page && !IsGlass(Chosen) && k->E0 && (k->Code == 0x48 || k->Code == 0x50)) {   /* up/down the colour schemes */
        int i = Chosen == SH_CLASSIC_THEME ? 2 : 1;
        i += k->Code == 0x48 ? -1 : 1;
        if (i < 0 || i > 2) return;
        if (i == 0 && !ShAeroCapable(NULL, 0)) { ShDing(); return; }
        Use(i == 0 ? SH_AERO_THEME : i == 1 ? 0 : SH_CLASSIC_THEME);
    }
    ShInvalidateWindow(w);
}

static BOOLEAN QueryClose(PSHWINDOW w) { UNREFERENCED_PARAMETER(w); if (Page) Back(FALSE); return TRUE; }
static VOID Opened(PSHWINDOW w)
{
    UNREFERENCED_PARAMETER(w);
    Page = 0;
    Focus = ~0u;
    GalScroll = 0;
    for (ULONG i = 0; i < SH_THEME_COUNT; i++) if (ShThemes[i].Custom || !ShThemes[i].Name) Thumbs[i] = NULL;   /* Theme Creator may have made more */
    ThumbsLoaded = FALSE;
}
static VOID Wheel(PSHWINDOW w, LONG Delta)
{
    if (Page) return;
    GalScroll -= Delta / 120 * 40;
    ClampGal(ShClientRect(w));
    ShInvalidateWindow(w);
}

VOID VistaPerInitialize(VOID)
{
    SHWINDOW *w = &VistaPerWindow;
    w->Title = "Personalization";
    w->Icon = ShIcons.Display16;
    w->Rect = MakeRect(70, 24, 800 + 2 * FRAME, 560 + TITLE_H + FRAME);
    w->MinW = 600;
    w->MinH = 440;
    w->Paint = Paint;
    w->HitTest = HitTest;
    w->Click = Click;
    w->Key = Key;
    w->Opened = Opened;
    w->Wheel = Wheel;
    w->QueryClose = QueryClose;
    ShRegisterWindow(w);
}
