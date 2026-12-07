// EN-only launcher: the main dialog (CCongigDlg, sic), its tab control and the About box. Falcom MFC dialog code
// (ClassWizard style) from the Steam build; see NOTES.md "Launcher (MFC)".
#include <stdio.h>
#include <string.h>

#include "config_ini.h"
#include "launcher_dialog.h"
#include "launcher_rebuild.h"
#include "steam.h"
#include "system_sav.h"

// About box constructor (inlined into CCongigDlg::OnSysCommand): loads dialog template 100.
CAboutDlg::CAboutDlg()
    : CDialog(IDD)
{
}

// The About box exchanges nothing.
void CAboutDlg::DoDataExchange(CDataExchange *pDX)
{
    CDialog::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialog)
END_MESSAGE_MAP()

IMPLEMENT_DYNAMIC(CCongigDlg, CDialog)

// Builds the main dialog and loads its icon (resource 128) from the module's resources.
CCongigDlg::CCongigDlg(CWnd *pParent)
    : CDialog(IDD_LAUNCHER_DIALOG, pParent)
{
    m_hIcon = AfxGetApp()->LoadIcon(128);
}

BEGIN_MESSAGE_MAP(CCongigDlg, CDialog)
    ON_WM_SYSCOMMAND()
    ON_WM_PAINT()
    ON_WM_QUERYDRAGICON()
    ON_WM_CTLCOLOR()
    ON_WM_CREATE()
    ON_BN_CLICKED(IDC_LAUNCHER_HELP, &CCongigDlg::OnHelp)
    ON_NOTIFY(TCN_SELCHANGE, IDC_LAUNCHER_TAB, &CCongigDlg::OnTcnSelchange)
    ON_BN_CLICKED(IDC_LAUNCHER_START, &CCongigDlg::OnStartGame)
    ON_WM_CLOSE()
    ON_BN_CLICKED(IDOK, &CCongigDlg::OnCloseButton)
    ON_BN_CLICKED(IDCANCEL, &CCongigDlg::OnCancelButton)
    ON_BN_CLICKED(IDC_LAUNCHER_RESET, &CCongigDlg::OnResetDefaults)
END_MESSAGE_MAP()

bool g_launcherStartGame;   // true when the launcher closes to start the game (EN 0x016126b0)
int g_launcherClosing;      // set to 1 by every handler that closes the launcher (EN 0x016126a8)
int g_launcherCancelled;    // set to 1 when the launcher is cancelled (EN 0x016126ac)

// The tab control is the only control the main dialog exchanges.
void CCongigDlg::DoDataExchange(CDataExchange *pDX)
{
    DDX_Control(pDX, IDC_LAUNCHER_TAB, m_tab);
}

// Swallows Enter, Esc and F1 key presses so they cannot close the launcher or open the help by accident.
BOOL CCongigDlg::PreTranslateMessage(MSG *pMsg)
{
    if (pMsg->message == WM_KEYDOWN) {
        if (pMsg->wParam == VK_RETURN || pMsg->wParam == VK_ESCAPE || pMsg->wParam == VK_F1) {
            return TRUE;
        }
    }
    return CDialog::PreTranslateMessage(pMsg);
}

// The loader keeps the two gamma settings as slider positions: stored value / LAUNCHER_GAMMA_DIVISOR +
// LAUNCHER_GAMMA_BASE.
const int LAUNCHER_GAMMA_DIVISOR = 2;
const int LAUNCHER_GAMMA_BASE = 50;
// Values of Launcher_LoadConfig's `part` argument.
const int LAUNCHER_LOAD_ALL = 0;      // every setting
const int LAUNCHER_LOAD_PAD = 1;      // only the pad assignments
const int LAUNCHER_LOAD_KEYBOARD = 2; // only the keyboard assignments
const int LAUNCHER_MAX_RESOLUTION = 5; // highest resolution index the page offers
const int LAUNCHER_TEXT_BYTES = 256;  // bytes of the path and lobby address locals

char g_launcherSettingsPath[256];   // settings file the main dialog reads at start-up (EN 0x01614960)
CCongigDlg *g_launcherDialog;       // the main dialog, set by OnInitDialog (EN 0x016126a0)
CDC g_launcherMemDC;                // memory DC of the main dialog (EN 0x016134b8)
CBitmap g_launcherBackdrop;         // dialog bitmap 138, selected into g_launcherMemDC (EN 0x00908960)
CBitmap g_launcherPattern;          // dialog bitmap 140 (EN 0x00908970)
CBrush g_launcherBackdropBrush;     // pattern brush made from g_launcherBackdrop (EN 0x00908980)
CBrush g_launcherPatternBrush;      // pattern brush made from g_launcherPattern (EN 0x00908988)

const int IDS_LAUNCHER_ABOUTBOX = 0x65;       // string resource of the "About" system-menu entry
const int IDB_LAUNCHER_BACKDROP = 0x8a;       // bitmap resource painted behind the dialog
const int IDB_LAUNCHER_PATTERN = 0x8c;        // bitmap resource used as a brush pattern
const int LAUNCHER_PROBE_UNITS = 100;   // dialog units converted to pixels to get the scale
const float LAUNCHER_DESIGN_WIDTH = 175.0f;   // dialog units of the design width
const float LAUNCHER_DESIGN_HEIGHT = 150.0f;  // dialog units of the design height

// Converts a stored key setting into the row of the keyboard page's list (settings from 7 on sit two rows lower, as
// in Launcher_SettingToListRow).
static int ListRowOfKey(int setting)
{
    if (setting >= LAUNCHER_SKIPPED_LIST_FIRST) {
        setting -= LAUNCHER_SKIPPED_LIST_COUNT;
    }
    return setting;
}

// Builds the main dialog's contents: adds the About entry to the system menu and sets the icon, creates the six
// pages inside the tab control, shows the title page, loads every setting from the settings file into the pages,
// creates the off-screen DC and brushes from the dialog bitmaps and enables or disables the dependent controls.
// Called by MFC when the main dialog is created.
BOOL CCongigDlg::OnInitDialog()
{
    CDialog::OnInitDialog();
    g_launcherDialog = this;
    SetWindowText("Gurumin Ver.1.4 (STEAM)");
    Launcher_PrepareSaveFolders();
    int copied = 0;
    char ch;
    do {
        ch = g_launcherConfigPath[copied];
        g_launcherSettingsPath[copied++] = ch;
    } while (ch != 0);

    CMenu *systemMenu = GetSystemMenu(FALSE);
    if (systemMenu != NULL) {
        CString aboutText;
        aboutText.LoadString(IDS_LAUNCHER_ABOUTBOX);
        if (!aboutText.IsEmpty()) {
            systemMenu->AppendMenu(MF_SEPARATOR);
            systemMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, aboutText);
        }
    }
    SetIcon(m_hIcon, TRUE);
    SetIcon(m_hIcon, FALSE);

    m_tab.InsertItem(TCIF_TEXT, 0, "Title", 0, 0);
    m_tab.InsertItem(TCIF_TEXT, 1, "Graphics  /  Audio", 0, 0);
    m_tab.InsertItem(TCIF_TEXT, 2, "Gamepad", 0, 0);
    m_tab.InsertItem(TCIF_TEXT, 3, "Keyboard && Mouse", 0, 0);
    g_videoPage.Create(IDD_VIDEO_DIALOG, &m_tab);
    g_netPage.Create(IDD_NET_DIALOG, &m_tab);
    g_padPage.Create(IDD_PAD_DIALOG, &m_tab);
    g_kbPage.Create(IDD_KEYBOARD_DIALOG, &m_tab);
    g_osePage.Create(IDD_OSE_DIALOG, &m_tab);
    g_titlePage.Create(IDD_TITLE_DIALOG, &m_tab);

    // Fit the title page into the tab control's display area (same scaling as ShowPage).
    CRect unit(LAUNCHER_PROBE_UNITS, LAUNCHER_PROBE_UNITS, LAUNCHER_PROBE_UNITS,
               LAUNCHER_PROBE_UNITS);
    MapDialogRect(&unit);
    float scaleX = (float)unit.left / LAUNCHER_DESIGN_WIDTH;
    float scaleY = (float)unit.top / LAUNCHER_DESIGN_HEIGHT;
    RECT area = { -3, 0, 872, 419 };
    m_tab.SendMessage(TCM_ADJUSTRECT, FALSE, (LPARAM)&area);
    area.right = (int)((float)area.right * scaleX);
    area.bottom = (int)((float)area.bottom * scaleY);
    g_titlePage.ShowWindow(SW_SHOW);
    g_titlePage.MoveWindow(area.left, area.top, area.right - area.left, area.bottom - area.top, TRUE);

    // Load the settings of every page.
    char lobbyAddress[LAUNCHER_TEXT_BYTES];
    lobbyAddress[0] = 0;
    Config_GetString(g_launcherSettingsPath, "CONFIG", "LOBBYADD1", lobbyAddress);
    if (lobbyAddress[0] == 0) {
        strcpy(lobbyAddress, "192.168.1.3");   // default lobby server address
    }
    g_netPage.m_lobbyAddress.SetString(lobbyAddress, (int)strlen(lobbyAddress));
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "RESOLUTION", &g_videoPage.m_resolution);
    if (g_videoPage.m_resolution > LAUNCHER_MAX_RESOLUTION) {
        g_videoPage.m_resolution = 0;   // unknown resolution index: back to the first
    }
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "FULLSCREEN", &g_videoPage.m_windowed);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "HDVS", &g_videoPage.m_hwVertexShader);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "TEX4", &g_videoPage.m_highQualityTexture);
        g_videoPage.m_highQualityTexture = g_videoPage.m_highQualityTexture == 0;
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "TEXD", &g_videoPage.m_uncompressedTextures);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "ANTI", &g_videoPage.m_antiAlias);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "ANTISUB", &g_videoPage.m_textureFiltering);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "FILTER", &g_videoPage.m_multiSampling);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "FADE", &g_videoPage.m_crossFade);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "MIRR", &g_videoPage.m_reflections);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "SOUND", &g_videoPage.m_audioEnable);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "DOF", &g_videoPage.m_depthOfField);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "VRAM", &g_videoPage.m_combo403);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "VRAM2", &g_videoPage.m_combo407);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "EFFECT", &g_videoPage.m_shadowComplexity);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "SHADOW", &g_videoPage.m_shadowQuality);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "BLUR", &g_videoPage.m_blurEffect);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "FOG", &g_videoPage.m_fogEffect);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "NOAVI", &g_videoPage.m_skipVideo);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "VPRE", &g_videoPage.m_preset);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "CMAKE", &g_videoPage.m_cacheAtStartup);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "NOAUTOUP", &g_netPage.m_noPatch);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "TIEN", &g_videoPage.m_delayMs);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "AUTOJUMP", &g_kbPage.m_swapAttackMove);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "WROT", &g_kbPage.m_wheelCamera);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "WJUMP2", &g_kbPage.m_dashDoubleClick);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "WJUMP3", &g_padPage.m_check41e);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "KANDO", &g_padPage.m_pos423);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "KANDO2", &g_padPage.m_pos429);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "USEVOICE", &g_videoPage.m_playVoices);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "USEGAMMA", &g_videoPage.m_gammaSettings);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "BGMDOUKI", &g_videoPage.m_sync);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "VSK", &g_videoPage.m_complexityShader);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "VSYNC", &g_videoPage.m_vsyncOff);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "USEBKB", &g_videoPage.m_useBackBuffer);
        if (Config_HasInt(g_launcherSettingsPath, "CONFIG", "USEBKB") == 0) {
            g_videoPage.m_useBackBuffer = 1;
        }
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "USE32", &g_videoPage.m_color32bit);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "USEDX8", &g_videoPage.m_directX81);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "USEDX9", &g_videoPage.m_directX9);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "USETKUSE", &g_videoPage.m_reflectionEffect);
        if (Config_HasInt(g_launcherSettingsPath, "CONFIG", "USETKUSE") == 0) {
            g_videoPage.m_reflectionEffect = 1;
        }
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "BGMVOL", &g_videoPage.m_bgmVolume);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "SEVOL", &g_videoPage.m_seVolume);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "SOUND3D", &g_videoPage.m_combo415);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "SOUND3D2", &g_videoPage.m_combo414);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "SOUNDTP", &g_videoPage.m_combo40e);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "SOUNDTP2", &g_videoPage.m_combo40f);
        int gamma;
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "GAMMA", &gamma);
        g_videoPage.m_contrast = gamma / LAUNCHER_GAMMA_DIVISOR + LAUNCHER_GAMMA_BASE;
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "GAMMA2", &gamma);
        g_videoPage.m_brightness = gamma / LAUNCHER_GAMMA_DIVISOR + LAUNCHER_GAMMA_BASE;
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "USEJP", &g_padPage.m_check3eb);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "USEVB", &g_padPage.m_check425);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "EKEY1", &g_padPage.m_check424);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "EKEY2", &g_padPage.m_check426);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "EKEY3", &g_padPage.m_check427);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "EKEY4", &g_padPage.m_check428);
        Config_GetInt(g_launcherSettingsPath, "CONFIG", "NOUDXI", &g_padPage.m_check42a);
    int key;
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY01", &key);
        g_kbPage.m_dash = ListRowOfKey(key);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY02", &key);
        g_kbPage.m_moveLeft = ListRowOfKey(key);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY03", &key);
        g_kbPage.m_moveForward = ListRowOfKey(key);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY04", &key);
        g_kbPage.m_attack = ListRowOfKey(key);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY05", &key);
        g_kbPage.m_cameraForward = ListRowOfKey(key);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY07", &key);
        g_kbPage.m_moveRight = ListRowOfKey(key);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY08", &key);
        g_kbPage.m_moveBackward = ListRowOfKey(key);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY09", &key);
        g_kbPage.m_jump = ListRowOfKey(key);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY10", &key);
        g_kbPage.m_cameraEnemy = ListRowOfKey(key);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY11", &key);
        g_kbPage.m_cameraLeft = ListRowOfKey(key);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY14", &key);
        g_kbPage.m_menu = ListRowOfKey(key);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "KEY15", &key);
        g_kbPage.m_cameraRight = ListRowOfKey(key);

        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD01", &g_padPage.m_00d0);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD02", &g_padPage.m_00ec);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD03", &g_padPage.m_00f0);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD04", &g_padPage.m_00f4);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD05", &g_padPage.m_00f8);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD06", &g_padPage.m_00fc);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD07", &g_padPage.m_0100);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD08", &g_padPage.m_0104);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD09", &g_padPage.m_0108);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD10", &g_padPage.m_00e8);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD11", &g_padPage.m_00e4);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD12", &g_padPage.m_00e0);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD13", &g_padPage.m_00dc);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD14", &g_padPage.m_00d8);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PAD15", &g_padPage.m_00d4);
        Config_GetInt(g_launcherSettingsPath, "KEYCONFIG", "PADID", &g_padPage.m_0110);

    sprintf(g_launcherSettingsPath, "%s\\config.ini", g_launcherSaveDir);
    g_padPage.ShowAssignments(FALSE);
    g_kbPage.UpdateData(FALSE);
    g_videoPage.UpdateData(FALSE);
    g_netPage.UpdateData(FALSE);

    CDC *screen = CDC::FromHandle(::GetDC(m_hWnd));
    g_launcherMemDC.Attach(::CreateCompatibleDC(screen->GetSafeHdc()));
    HINSTANCE resources = AfxGetModuleState()->m_hCurrentResourceHandle;
    g_launcherBackdrop.Attach(::LoadBitmap(resources, MAKEINTRESOURCE(IDB_LAUNCHER_BACKDROP)));
    if (g_launcherBackdrop.m_hObject) {
        ::SelectObject(g_launcherMemDC.m_hDC, g_launcherBackdrop.m_hObject);
    }
    resources = AfxGetModuleState()->m_hCurrentResourceHandle;
    g_launcherPattern.Attach(::LoadBitmap(resources, MAKEINTRESOURCE(IDB_LAUNCHER_PATTERN)));
    g_launcherBackdropBrush.Attach(::CreatePatternBrush((HBITMAP)g_launcherBackdrop.m_hObject));
    g_launcherPatternBrush.Attach(::CreatePatternBrush((HBITMAP)g_launcherPattern.m_hObject));
    ::ReleaseDC(m_hWnd, screen->m_hDC);

    if (::SendMessageA(g_videoPage.m_combo415Ctrl.m_hWnd, CB_GETCURSEL, 0, 0) == 1) {
        g_videoPage.m_combo414Ctrl.EnableWindow(TRUE);
    } else {
        g_videoPage.m_combo414Ctrl.EnableWindow(FALSE);
    }
    if (g_videoPage.m_useBackBuffer == 0) {
        g_videoPage.m_crossFadeCtrl.EnableWindow(FALSE);
        g_videoPage.m_blurEffectCtrl.EnableWindow(FALSE);
        ::SendMessageA(g_videoPage.m_crossFadeCtrl.m_hWnd, BM_SETCHECK, 0, 0);
        ::SendMessageA(g_videoPage.m_blurEffectCtrl.m_hWnd, BM_SETCHECK, 0, 0);
    } else {
        g_videoPage.m_crossFadeCtrl.EnableWindow(TRUE);
        g_videoPage.m_blurEffectCtrl.EnableWindow(TRUE);
    }
    return TRUE;
}

// Tab changed: shows the page of the newly selected tab.
void CCongigDlg::OnTcnSelchange(NMHDR *pNMHDR, LRESULT *pResult)
{
    ShowPage(m_tab.GetCurSel());
    *pResult = 0;
}

// Shows the page that belongs to tab `page` inside the tab control's display area, scaled from dialog units to
// pixels, and hides every other page.
void CCongigDlg::ShowPage(int page)
{
    CWnd *shown;

    g_padPage.ShowWindow(SW_HIDE);
    g_kbPage.ShowWindow(SW_HIDE);
    g_videoPage.ShowWindow(SW_HIDE);
    g_netPage.ShowWindow(SW_HIDE);
    g_titlePage.ShowWindow(SW_HIDE);

    CRect unit(100, 100, 100, 100);   // 100 dialog units in each direction, converted to pixels below
    MapDialogRect(&unit);
    float scaleX = (float)unit.left / 175.0f;
    float scaleY = (float)unit.top / 150.0f;
    RECT area = { -3, 0, 872, 419 };  // display area of the 175 x 150 dialog-unit design size
    m_tab.SendMessage(TCM_ADJUSTRECT, FALSE, (LPARAM)&area);
    area.right = (int)((float)area.right * scaleX);
    area.bottom = (int)((float)area.bottom * scaleY);

    if (page == 1) {
        g_videoPage.ShowWindow(SW_SHOW);
        shown = &g_videoPage;
    } else if (page == 2) {
        g_padPage.ShowWindow(SW_SHOW);
        shown = &g_padPage;
    } else if (page == 3) {
        g_kbPage.ShowWindow(SW_SHOW);
        shown = &g_kbPage;
    } else if (page == 0) {
        g_titlePage.ShowWindow(SW_SHOW);
        shown = &g_titlePage;
    } else {
        return;
    }
    shown->MoveWindow(area.left, area.top, area.right - area.left, area.bottom - area.top, TRUE);
}

// Loads the launcher settings from bin\gurumin.def of the install folder into the members of the page objects, then
// refreshes the pages. `part` is LAUNCHER_LOAD_ALL (lobby address, graphics, audio, keyboard and pad settings),
// LAUNCHER_LOAD_PAD (pad assignments and their lists) or LAUNCHER_LOAD_KEYBOARD (keyboard assignments). Called by the
// Reset To Default button (all), the pad page (pad) and the keyboard page (keyboard).
void Launcher_LoadConfig(int part)
{
    char path[LAUNCHER_TEXT_BYTES];
    char lobbyAddress[LAUNCHER_TEXT_BYTES];
    sprintf(path, "%s\\bin\\gurumin.def", g_launcherInstallDir);
    lobbyAddress[0] = 0;
    Config_GetString(path, "CONFIG", "LOBBYADD1", lobbyAddress);
    if (lobbyAddress[0] == 0) {
        strcpy(lobbyAddress, "192.168.1.3");   // default lobby server address
    }
    g_netPage.m_lobbyAddress.SetString(lobbyAddress, (int)strlen(lobbyAddress));
    if (part == LAUNCHER_LOAD_ALL) {
        Config_GetInt(path, "CONFIG", "RESOLUTION", &g_videoPage.m_resolution);
        Config_GetInt(path, "CONFIG", "FULLSCREEN", &g_videoPage.m_windowed);
        Config_GetInt(path, "CONFIG", "HDVS", &g_videoPage.m_hwVertexShader);
        Config_GetInt(path, "CONFIG", "TEX4", &g_videoPage.m_highQualityTexture);
        g_videoPage.m_highQualityTexture = g_videoPage.m_highQualityTexture == 0;
        Config_GetInt(path, "CONFIG", "TEXD", &g_videoPage.m_uncompressedTextures);
        Config_GetInt(path, "CONFIG", "ANTI", &g_videoPage.m_antiAlias);
        Config_GetInt(path, "CONFIG", "ANTISUB", &g_videoPage.m_textureFiltering);
        Config_GetInt(path, "CONFIG", "FILTER", &g_videoPage.m_multiSampling);
        Config_GetInt(path, "CONFIG", "FADE", &g_videoPage.m_crossFade);
        Config_GetInt(path, "CONFIG", "MIRR", &g_videoPage.m_reflections);
        Config_GetInt(path, "CONFIG", "SOUND", &g_videoPage.m_audioEnable);
        Config_GetInt(path, "CONFIG", "DOF", &g_videoPage.m_depthOfField);
        Config_GetInt(path, "CONFIG", "VRAM", &g_videoPage.m_combo403);
        Config_GetInt(path, "CONFIG", "VRAM2", &g_videoPage.m_combo407);
        Config_GetInt(path, "CONFIG", "EFFECT", &g_videoPage.m_shadowComplexity);
        Config_GetInt(path, "CONFIG", "SHADOW", &g_videoPage.m_shadowQuality);
        Config_GetInt(path, "CONFIG", "BLUR", &g_videoPage.m_blurEffect);
        Config_GetInt(path, "CONFIG", "FOG", &g_videoPage.m_fogEffect);
        Config_GetInt(path, "CONFIG", "NOAVI", &g_videoPage.m_skipVideo);
        Config_GetInt(path, "CONFIG", "VPRE", &g_videoPage.m_preset);
        Config_GetInt(path, "CONFIG", "CMAKE", &g_videoPage.m_cacheAtStartup);
        Config_GetInt(path, "CONFIG", "NOAUTOUP", &g_netPage.m_noPatch);
        Config_GetInt(path, "CONFIG", "TIEN", &g_videoPage.m_delayMs);
        Config_GetInt(path, "CONFIG", "AUTOJUMP", &g_kbPage.m_swapAttackMove);
        Config_GetInt(path, "CONFIG", "WROT", &g_kbPage.m_wheelCamera);
        Config_GetInt(path, "CONFIG", "WJUMP2", &g_kbPage.m_dashDoubleClick);
        Config_GetInt(path, "CONFIG", "WJUMP3", &g_padPage.m_check41e);
        Config_GetInt(path, "CONFIG", "KANDO", &g_padPage.m_pos423);
        Config_GetInt(path, "CONFIG", "KANDO2", &g_padPage.m_pos429);
        Config_GetInt(path, "CONFIG", "USEVOICE", &g_videoPage.m_playVoices);
        Config_GetInt(path, "CONFIG", "USEGAMMA", &g_videoPage.m_gammaSettings);
        Config_GetInt(path, "CONFIG", "BGMDOUKI", &g_videoPage.m_sync);
        Config_GetInt(path, "CONFIG", "VSK", &g_videoPage.m_complexityShader);
        Config_GetInt(path, "CONFIG", "VSYNC", &g_videoPage.m_vsyncOff);
        Config_GetInt(path, "CONFIG", "USEBKB", &g_videoPage.m_useBackBuffer);
        if (Config_HasInt(path, "CONFIG", "USEBKB") == 0) {
            g_videoPage.m_useBackBuffer = 1;
        }
        Config_GetInt(path, "CONFIG", "USE32", &g_videoPage.m_color32bit);
        Config_GetInt(path, "CONFIG", "USEDX8", &g_videoPage.m_directX81);
        Config_GetInt(path, "CONFIG", "USEDX9", &g_videoPage.m_directX9);
        Config_GetInt(path, "CONFIG", "USETKUSE", &g_videoPage.m_reflectionEffect);
        if (Config_HasInt(path, "CONFIG", "USETKUSE") == 0) {
            g_videoPage.m_reflectionEffect = 1;
        }
        Config_GetInt(path, "CONFIG", "BGMVOL", &g_videoPage.m_bgmVolume);
        Config_GetInt(path, "CONFIG", "SEVOL", &g_videoPage.m_seVolume);
        Config_GetInt(path, "CONFIG", "SOUND3D", &g_videoPage.m_combo415);
        Config_GetInt(path, "CONFIG", "SOUND3D2", &g_videoPage.m_combo414);
        Config_GetInt(path, "CONFIG", "SOUNDTP", &g_videoPage.m_combo40e);
        Config_GetInt(path, "CONFIG", "SOUNDTP2", &g_videoPage.m_combo40f);
        int gamma;
        Config_GetInt(path, "CONFIG", "GAMMA", &gamma);
        g_videoPage.m_contrast = gamma / LAUNCHER_GAMMA_DIVISOR + LAUNCHER_GAMMA_BASE;
        Config_GetInt(path, "CONFIG", "GAMMA2", &gamma);
        g_videoPage.m_brightness = gamma / LAUNCHER_GAMMA_DIVISOR + LAUNCHER_GAMMA_BASE;
        Config_GetInt(path, "CONFIG", "USEJP", &g_padPage.m_check3eb);
        Config_GetInt(path, "CONFIG", "USEVB", &g_padPage.m_check425);
        Config_GetInt(path, "CONFIG", "EKEY1", &g_padPage.m_check424);
        Config_GetInt(path, "CONFIG", "EKEY2", &g_padPage.m_check426);
        Config_GetInt(path, "CONFIG", "EKEY3", &g_padPage.m_check427);
        Config_GetInt(path, "CONFIG", "EKEY4", &g_padPage.m_check428);
        Config_GetInt(path, "CONFIG", "NOUDXI", &g_padPage.m_check42a);
    }
    if (part == LAUNCHER_LOAD_ALL || part == LAUNCHER_LOAD_KEYBOARD) {
        Config_GetInt(path, "KEYCONFIG", "KEY01", &g_kbPage.m_dash);
        Config_GetInt(path, "KEYCONFIG", "KEY02", &g_kbPage.m_moveLeft);
        Config_GetInt(path, "KEYCONFIG", "KEY03", &g_kbPage.m_moveForward);
        Config_GetInt(path, "KEYCONFIG", "KEY04", &g_kbPage.m_attack);
        Config_GetInt(path, "KEYCONFIG", "KEY05", &g_kbPage.m_cameraForward);
        Config_GetInt(path, "KEYCONFIG", "KEY07", &g_kbPage.m_moveRight);
        Config_GetInt(path, "KEYCONFIG", "KEY08", &g_kbPage.m_moveBackward);
        Config_GetInt(path, "KEYCONFIG", "KEY09", &g_kbPage.m_jump);
        Config_GetInt(path, "KEYCONFIG", "KEY10", &g_kbPage.m_cameraEnemy);
        Config_GetInt(path, "KEYCONFIG", "KEY11", &g_kbPage.m_cameraLeft);
        Config_GetInt(path, "KEYCONFIG", "KEY14", &g_kbPage.m_menu);
        Config_GetInt(path, "KEYCONFIG", "KEY15", &g_kbPage.m_cameraRight);
    }
    if (part == LAUNCHER_LOAD_ALL || part == LAUNCHER_LOAD_PAD) {
        Config_GetInt(path, "KEYCONFIG", "PAD01", &g_padPage.m_00d0);
        Config_GetInt(path, "KEYCONFIG", "PAD02", &g_padPage.m_00ec);
        Config_GetInt(path, "KEYCONFIG", "PAD03", &g_padPage.m_00f0);
        Config_GetInt(path, "KEYCONFIG", "PAD04", &g_padPage.m_00f4);
        Config_GetInt(path, "KEYCONFIG", "PAD05", &g_padPage.m_00f8);
        Config_GetInt(path, "KEYCONFIG", "PAD06", &g_padPage.m_00fc);
        Config_GetInt(path, "KEYCONFIG", "PAD07", &g_padPage.m_0100);
        Config_GetInt(path, "KEYCONFIG", "PAD08", &g_padPage.m_0104);
        Config_GetInt(path, "KEYCONFIG", "PAD09", &g_padPage.m_0108);
        Config_GetInt(path, "KEYCONFIG", "PAD10", &g_padPage.m_00e8);
        Config_GetInt(path, "KEYCONFIG", "PAD11", &g_padPage.m_00e4);
        Config_GetInt(path, "KEYCONFIG", "PAD12", &g_padPage.m_00e0);
        Config_GetInt(path, "KEYCONFIG", "PAD13", &g_padPage.m_00dc);
        Config_GetInt(path, "KEYCONFIG", "PAD14", &g_padPage.m_00d8);
        Config_GetInt(path, "KEYCONFIG", "PAD15", &g_padPage.m_00d4);
        Config_GetInt(path, "KEYCONFIG", "PADID", &g_padPage.m_0110);
    }
    if (part == LAUNCHER_LOAD_ALL || part == LAUNCHER_LOAD_PAD) {
        g_padPage.ShowAssignments(FALSE);
    }
    if (part == LAUNCHER_LOAD_ALL || part == LAUNCHER_LOAD_KEYBOARD) {
        g_kbPage.UpdateData(FALSE);
    }
    if (part == LAUNCHER_LOAD_ALL) {
        g_videoPage.UpdateData(FALSE);
        g_netPage.UpdateData(FALSE);
    }
    if (::SendMessageA(g_videoPage.m_combo415Ctrl.m_hWnd, CB_GETCURSEL, 0, 0) == 1) {
        g_videoPage.m_combo414Ctrl.EnableWindow(TRUE);
    } else {
        g_videoPage.m_combo414Ctrl.EnableWindow(FALSE);
    }
    if (g_videoPage.m_useBackBuffer == 0) {
        g_videoPage.m_crossFadeCtrl.EnableWindow(FALSE);
        g_videoPage.m_blurEffectCtrl.EnableWindow(FALSE);
        ::SendMessageA(g_videoPage.m_crossFadeCtrl.m_hWnd, BM_SETCHECK, 0, 0);
        ::SendMessageA(g_videoPage.m_blurEffectCtrl.m_hWnd, BM_SETCHECK, 0, 0);
        return;
    }
    g_videoPage.m_crossFadeCtrl.EnableWindow(TRUE);
    g_videoPage.m_blurEffectCtrl.EnableWindow(TRUE);
}

// "Reset To Default": after confirmation reloads the default settings.
void CCongigDlg::OnResetDefaults()
{
    if (MessageBox("Are you sure you want to restore default settings?", "Confirm", MB_YESNO) == IDYES) {
        Launcher_LoadConfig(0);
    }
}

// "Start Game": refuses to leave while the pad or keyboard assignment is incomplete (switching to that tab), else
// closes the launcher with the start flag set.
void CCongigDlg::OnStartGame()
{
    if (g_padPage.IsStartRefused(this)) {
        m_tab.SetCurSel(2);
        ShowPage(2);
        return;
    }
    if (g_kbPage.IsStartRefused(this)) {
        m_tab.SetCurSel(3);
        ShowPage(3);
        return;
    }
    g_launcherStartGame = true;
    g_launcherClosing = 1;
    Launcher_SaveSettings();
    OnOK();
}

// "Close" button: same checks as Start Game, but closes without starting the game.
void CCongigDlg::OnCloseButton()
{
    if (g_padPage.IsStartRefused(this)) {
        m_tab.SetCurSel(2);
        ShowPage(2);
        return;
    }
    if (g_kbPage.IsStartRefused(this)) {
        m_tab.SetCurSel(3);
        ShowPage(3);
        return;
    }
    g_launcherStartGame = false;
    g_launcherClosing = 1;
    Launcher_SaveSettings();
    OnOK();
}

// "Cancel" button: closes without starting the game and flags the launcher as cancelled.
void CCongigDlg::OnCancelButton()
{
    g_launcherStartGame = false;
    g_launcherClosing = 1;
    g_launcherCancelled = 1;
    Launcher_SaveSettings();
    OnCancel();
}

// Window close box: closes without starting the game.
void CCongigDlg::OnClose()
{
    g_launcherStartGame = false;
    g_launcherClosing = 1;
    Launcher_SaveSettings();
    CDialog::OnClose();
}

// Help button: opens the PDF manual in the associated viewer.
void CCongigDlg::OnHelp()
{
    ShellExecute(NULL, "open", "manual.pdf", NULL, NULL, SW_SHOWNORMAL);
}

// Window creation: sets the window class name "Falcom" and lets the base class finish; -1 means failure.
int CCongigDlg::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    lpCreateStruct->lpszClass = "Falcom";
    if (CDialog::OnCreate(lpCreateStruct) == -1) {
        return -1;
    }
    return 0;
}

// Paints the dialog; while minimised, draws the dialog icon centred in the client area instead.
void CCongigDlg::OnPaint()
{
    if (IsIconic()) {
        CPaintDC dc(this);
        SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

        int cxIcon = GetSystemMetrics(SM_CXICON);
        int cyIcon = GetSystemMetrics(SM_CYICON);
        CRect rect;
        GetClientRect(&rect);
        int x = (rect.Width() - cxIcon + 1) / 2;
        int y = (rect.Height() - cyIcon + 1) / 2;
        dc.DrawIcon(x, y, m_hIcon);
    } else {
        CDialog::OnPaint();
    }
}

// Cursor shown while the minimised window is dragged: the dialog icon.
HCURSOR CCongigDlg::OnQueryDragIcon()
{
    return static_cast<HCURSOR>(m_hIcon);
}

// System-menu commands: the About entry opens the About box, everything else goes to the base class.
void CCongigDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
    if ((nID & 0xFFF0) == IDM_ABOUTBOX) {
        CAboutDlg dlgAbout;
        dlgAbout.DoModal();
    } else {
        CDialog::OnSysCommand(nID, lParam);
    }
}

// Makes static texts and check boxes draw with a transparent background over the dialog bitmap.
HBRUSH CCongigDlg::OnCtlColor(CDC *pDC, CWnd *pWnd, UINT nCtlColor)
{
    HBRUSH hbr = CDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    pDC->SetBkMode(TRANSPARENT);
    return hbr;
}

char g_launcherShowDialog = 1;              // cleared by /SKIP or when the Steam client window exists (EN 0x0090895c)
CCongigDlg *g_launcherActiveDialog;         // the main dialog while InitInstance runs it (EN 0x016126a4)

// Copies the text of `source`, terminator included.
static void CopyText(char *dest, const char *source)
{
    while ((*dest++ = *source++) != 0) {
    }
}

// Packs one flag byte per item id into a bit set (bit k = flag k).
static void PackItemHistory(const unsigned char *flags, unsigned char *bits)
{
    unsigned char mask = 1;
    for (int i = 0; i < ITEM_HISTORY_BITS; i++) {
        if (flags[i]) {
            bits[i >> 3] |= mask;
        }
        mask = (unsigned char)((mask << 1) | (mask >> 7));
    }
}

// Launcher entry point (EN 0x006e7470; defined in this file because the original inlines the main dialog's
// constructor and destructor into it, which only happens inside one translation unit). Needs the Steam client; builds the main dialog on the stack, reads the command line (/SKIP
// bypasses the dialog, /REBUILD rebuilds the global item history in system.sav from the gdataNN.sav cloud saves and
// the Steam achievements), finds the install folder, runs the dialog and, when the player chose to start, hands over to
// the game. Always returns FALSE so MFC exits after this call. Called by MFC at start-up.
BOOL CLauncherApp::InitInstance()
{
    if (!SteamAPI_Init()) {
        ::MessageBoxA(NULL, "Steam must be running to play this game.", NULL, MB_ICONERROR | MB_SYSTEMMODAL);
        return FALSE;
    }
    CCongigDlg dlg;
    g_launcherActiveDialog = &dlg;

    char commandLine[256];
    char scratch[256];
    CopyText(commandLine, ::GetCommandLineA());
    CopyText(scratch, ::GetCommandLineA());
    CopyText(scratch, ::GetCommandLineA());
    if (strstr(commandLine, "/SKIP") || strstr(commandLine, "/skip") || ::FindWindowA("CUIEngineWin32", "Steam")) {
        g_launcherShowDialog = 0;
        g_launcherStartGame = true;
    }

    if (!strstr(commandLine, "/REBUILD") && !strstr(commandLine, "/rebuild")) {
        AfxInternal_004172c1(NULL);
        if (g_launcherShowDialog) {
            ::GetModuleFileNameA(NULL, g_launcherInstallDir, sizeof(g_launcherInstallDir));
            // Cut the module path back to its folder (keep the last backslash).
            char *last = g_launcherInstallDir + strlen(g_launcherInstallDir) - 1;
            while (*last != '\\') {
                *last-- = 0;
            }
            m_pMainWnd = &dlg;
            dlg.DoModal();
            if (!g_launcherStartGame) {
                return FALSE;
            }
            MSG msg;
            while (::PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
            }
        }
        if (g_launcherStartGame) {
            Game_Run(::GetModuleHandleA(NULL), ::GetCommandLineA());
        }
        return FALSE;
    }

    // /REBUILD: collect the unlocked items of every global save and of the achievements into the item history.
    unsigned int historyWords[ITEM_HISTORY_BYTES / 4] = { 0 };
    unsigned char *history = (unsigned char *)historyWords;   // the bit set as bytes
    const char *message;
    if (!SteamAPI_Init()) {
        message = "Global item history has not been found (system.sav)";
    } else {
        GdataFile file;
        char fileName[128];
        for (int slot = 0; slot < GDATA_SLOT_COUNT; slot++) {
            sprintf(fileName, "gdata%02d.sav", slot);
            if (!SteamRemoteStorage()->FileExists(fileName)) {
                continue;
            }
            SteamRemoteStorage()->FileRead(fileName, &file, GDATA_FILE_BYTES);
            int seed = file.seed;
            sprintf(scratch, "gdata%02d", slot);
            scratch[0] += (char)seed;
            scratch[2] += (char)seed;
            scratch[4] += (char)seed;
            scratch[6] += (char)seed;
            char table[70] = "!~_Q#xDRgd-d&yfg&'(8)(5(594er2f4asf5f6e5f4s5fvwyjk%fgqTUCFD4568r";
            char key[16] = "GURUguruMinmIN_";
            _strupr(scratch);
            strncpy(table + GDATA_NAME_OFFSET, scratch, GDATA_NAME_LENGTH);
            for (int i = 0; i < GDATA_SCRAMBLED_BYTES; i++) {
                file.data[i] = (key[i % GDATA_KEY_PERIOD] + (i & 7)) * table[i & GDATA_TABLE_MASK] ^ ~file.data[i];
            }
            PackItemHistory(&file.data[GDATA_ITEM_FLAGS_OFFSET], history);
        }

        AchievementItem items[ACHIEVEMENT_COUNT] = {
    { 0x3b, "bookshelf" },
    { 0x44, "shoebox" },
    { 0x4a, "boombox" },
    { 0x49, "phonograph" },
    { 0x4b, "stereo" },
    { 0x3f, "couch" },
    { 0x3c, "table" },
    { 0x42, "fancy_shelf" },
    { 0x45, "hat_rack" },
    { 0x31, "potted_plant" },
    { 0x43, "umbrella_box" },
    { 0x41, "dresser" },
    { 0x46, "ducky" },
    { 0x47, "toy_car" },
    { 0x48, "teddy_bear" },
    { 0x3a, "low_table" },
    { 0x40, "cedar_chest" },
    { 0x32, "statue" },
    { 0x33, "old_scroll" },
    { 0x4e, "goldfish" },
    { 0x02, "wp_lots_of_roofs" },
    { 0x02, "wp_evening_stroll" },
    { 0x02, "wp_gas_mask_manga" },
    { 0x02, "wp_everyones_story" },
    { 0x02, "wp_nap_time" },
    { 0x02, "wp_device_and_gear" },
    { 0x02, "wp_a_young_hero" },
    { 0x02, "wp_a_boring_class" },
    { 0x02, "wp_yearning_for_home" },
        };
        memset(&file, 0, GDATA_FILE_BYTES);
        for (int i = 0; i < ACHIEVEMENT_COUNT; i++) {
            bool unlocked = false;
            SteamUserStats()->GetAchievement(items[i].name, &unlocked);
            if (unlocked) {
                file.data[GDATA_ITEM_FLAGS_OFFSET + items[i].itemId] = 1;
            }
        }
        PackItemHistory(&file.data[GDATA_ITEM_FLAGS_OFFSET], history);

        if (!SteamRemoteStorage()->FileExists("system.sav")) {
            message = "Global item history has not been found (system.sav)";
        } else {
            SystemSavImage system;
            SteamRemoteStorage()->FileRead("system.sav", &system, SYSTEM_SAV_SIZE);
            memcpy(system.itemHistory, history, ITEM_HISTORY_BYTES);
            SteamRemoteStorage()->FileWrite("system.sav", &system, SYSTEM_SAV_SIZE);
            message = "Global item history has been rebuilt from save data";
        }
    }
    ::MessageBoxA(NULL, message, "Gurumin", MB_OK);
    return FALSE;
}
