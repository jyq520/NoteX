/* NoteX - 游戏记事本 for Guild Wars 2 (Nexus addon, C / Win32)
 * v2: Notepad-like UI: 保存 / 设置 / 发公屏, channel picker, font / size / color /
 *     opacity, select-text-to-send (send selected lines only).
 * Toggle keybind: NOTEX_TOGGLE
 */
#include "Nexus.h"
#include <wchar.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef CP_UTF8
#define CP_UTF8 65001
#ifndef CP_ACP
#define CP_ACP 0
#endif
#endif

int WINAPI MultiByteToWideChar(UINT, DWORD, const char*, int, wchar_t*, int);
int WINAPI WideCharToMultiByte(UINT, DWORD, const wchar_t*, int, char*, int, const char*, int*);
ULONGLONG WINAPI GetTickCount64(void);

typedef struct {
    DWORD lStructSize; HWND hwndOwner; HINSTANCE hInstance; COLORREF rgbResult;
    COLORREF* lpCustColors; DWORD Flags; LPARAM lCustData; void* lpfnHook;
    const wchar_t* lpTemplateName;
} CHOOSECOLORW_T;
BOOL WINAPI ChooseColorW(CHOOSECOLORW_T*);
#define CC_RGBINIT 0x00000001
#define CC_FULLOPEN 0x00000002
#ifndef CB_FINDSTRINGEXACT
#define CB_FINDSTRINGEXACT 0x0158
#endif
#ifndef CB_ERR
#define CB_ERR (-1)
#endif

typedef struct { unsigned long Data1; unsigned short Data2; unsigned short Data3; unsigned char Data4[8]; } GUID_T;
HRESULT WINAPI CoInitializeEx(void*, DWORD);
HRESULT WINAPI CoCreateInstance(GUID_T*, void*, DWORD, GUID_T*, void**);
ULONG WINAPI CoUninitialize(void);

static GUID_T g_CLSID_SpVoice = {0x96749377, 0x3391, 0x11d2, {0x9e,0xe3,0x00,0xc0,0x4f,0x79,0x73,0x96}};
static GUID_T g_IID_ISpVoice  = {0x6c44df74, 0x72b9, 0x4992, {0xa1,0xec,0xef,0x99,0x6e,0x04,0x22,0xd4}};
static GUID_T g_CLSID_SpObjectToken = {0xef411752, 0x3736, 0x4cb4, {0x9c,0x8c,0x8e,0xf4,0xcc,0xb5,0x8e,0xfe}};
static GUID_T g_IID_ISpObjectToken  = {0x14056589, 0xe16c, 0x11d2, {0xbb,0x90,0x00,0xc0,0x4f,0x8e,0xe6,0xc0}};
BOOL WINAPI PlaySoundW(const wchar_t*, void*, DWORD);
#ifndef SND_FILENAME
#define SND_FILENAME 0x00020000
#endif
#ifndef SND_ASYNC
#define SND_ASYNC 0x0001
#endif

typedef struct { LONG cpMin, cpMax; } CHARRANGE_T;
typedef struct {
    UINT cbSize; DWORD dwMask; DWORD dwEffects; LONG yHeight; LONG yOffset;
    COLORREF crTextColor; BYTE bCharSet; BYTE bPitchAndFamily; wchar_t szFaceName[32];
} CHARFORMATW_T;
#ifndef CFM_FACE
#define CFM_FACE 0x20000000
#define CFM_SIZE 0x80000000
#define CFM_COLOR 0x40000000
#endif
#ifndef EM_SETCHARFORMAT
#define EM_SETCHARFORMAT 0x0444
#endif
#ifndef EM_SETBKGNDCOLOR
#define EM_SETBKGNDCOLOR 0x0443
#endif
#ifndef EM_EXGETSEL
#define EM_EXGETSEL 0x0434
#endif
#define SCF_SELECTION 0x0001
#define SCF_ALL 0x0004
#define SF_RTF 2
#define EM_STREAMIN 0x0449
#define EM_STREAMOUT 0x044A
typedef struct { DWORD_PTR dwCookie; DWORD dwError; void* pfnCallback; } EDITSTREAM_T;

static HMODULE g_msft = 0;
static int g_rich = 0;
__declspec(dllexport) void AddonLoad(AddonAPI_t* aApi);
__declspec(dllexport) void AddonUnload(void);

static AddonAPI_t* g_api = 0;
static AddonDefinition_t g_def;

#define IDC_EDIT      101
#define IDC_SEND      102
#define IDC_COPY      103
#define IDC_CLEAR     104
#define IDC_CHANNEL   105
#define IDC_RON       106
#define IDC_RMIN      107
#define IDC_RTEXT     108
#define IDC_ALPHA     109
#define IDC_TOPMOST   110
#define IDC_FONTSIZE  111
#define IDC_WHINT     112
#define IDC_SAVE      113
#define IDC_SETTINGS  114
#define IDC_COLOR     115
#define IDC_FONT      116
#define IDC_L_FONT    120
#define IDC_L_FS      121
#define IDC_L_ALPHA   122
#define IDC_L_CHAN    123
#define IDC_L_RMIN    124
#define IDC_L_RTEXT   125
#define IDC_VOICE     130
#define IDC_VOLUME    131
#define IDC_RATE      132
#define IDC_VOICECB   133
#define IDC_L_VOL     134
#define IDC_L_RATE    135
#define IDC_L_VOICE   136
#define IDC_RFONT     140
#define IDC_L_RFONT   141

static HWND g_wnd = 0, g_edit = 0;
static HWND g_save = 0, g_settings = 0, g_send = 0, g_channel = 0;
static HWND g_fontcb = 0, g_fs = 0, g_color = 0, g_alpha = 0, g_topmost = 0;
static HWND g_ron = 0, g_rmin = 0, g_rtext = 0;
static HWND g_l_font = 0, g_l_fs = 0, g_l_alpha = 0, g_l_chan = 0, g_l_rmin = 0, g_l_rtext = 0;
static HWND g_voice = 0, g_vol = 0, g_rate = 0, g_voicecb = 0, g_l_vol = 0, g_l_rate = 0, g_l_voice = 0;
static HWND g_rfont = 0, g_l_rfont = 0;
static wchar_t g_voiceIds[33][512]; static int g_voiceCount = 0;
static wchar_t g_autoVoiceId[512] = L"";
static HFONT g_font = 0, g_fontsmall = 0;
static HBRUSH g_brush = 0;
static wchar_t g_dir[600];
static wchar_t g_notesPath[660], g_setPath[660];

static struct {
    int alpha;
    int topmost;
    int remind_on;
    int remind_min;
    int fontsize;
    wchar_t prefix[96];        /* channel text, e.g. "/m 地图" */
    wchar_t fontname[64];
    COLORREF color;
    int settings_open;
    int remind_fontsize;
    int voice_on;
    int voice_vol;
    int voice_rate;
    wchar_t voice_id[512];
    wchar_t remind_text[256];
    int x, y, w, h;
} S;

static ULONGLONG g_lastRemind = 0;
static int g_dirty = 0;
static int g_suppress = 0;
static HANDLE g_uiThread = 0;
static DWORD g_uiTid = 0;
#define WM_NOTEX_TOGGLE (WM_APP + 1)
#define WM_NOTEX_QUIT   (WM_APP + 2)
static int g_wanted = 0; /* user intent: notepad open */
static void toggle_window(void);
static void layout(void);
static void apply_note_visibility(void);
static void add_combo_item(HWND cb, const wchar_t* t);

/* ---------- UTF-8 file helpers ---------- */
static int read_utf8(const wchar_t* path, wchar_t* out, int outcap) {
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
    DWORD sz, rd; char* buf; int n, skip = 0;
    if (h == INVALID_HANDLE_VALUE) { out[0] = 0; return 0; }
    sz = GetFileSize(h, 0);
    if (sz > 4 * 1024 * 1024) sz = 4 * 1024 * 1024;
    buf = (char*)malloc(sz + 1);
    if (!ReadFile(h, buf, sz, &rd, 0)) rd = 0;
    buf[rd] = 0; CloseHandle(h);
    if (rd >= 3 && (unsigned char)buf[0] == 0xEF && (unsigned char)buf[1] == 0xBB && (unsigned char)buf[2] == 0xBF) skip = 3;
    n = MultiByteToWideChar(CP_UTF8, 0, buf + skip, rd - skip, out, outcap - 1);
    if (n < 0) n = 0;
    out[n] = 0; free(buf);
    return n;
}
static int write_utf8(const wchar_t* path, const wchar_t* txt) {
    int len = (int)wcslen(txt);
    int need = WideCharToMultiByte(CP_UTF8, 0, txt, len, 0, 0, 0, 0);
    char* buf = (char*)malloc(need + 1);
    HANDLE h; DWORD wr;
    if (!buf) return 0;
    WideCharToMultiByte(CP_UTF8, 0, txt, len, buf, need, 0, 0);
    h = CreateFileW(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    if (h == INVALID_HANDLE_VALUE) { free(buf); return 0; }
    WriteFile(h, buf, need, &wr, 0);
    CloseHandle(h); free(buf);
    return 1;
}
static int atoi_w(const wchar_t* s) { int v = 0; while (*s == L' ') s++; while (*s >= L'0' && *s <= L'9') { v = v * 10 + (*s - L'0'); s++; } return v; }

/* ---------- settings ---------- */
static void load_settings(void) {
    wchar_t buf[2048]; wchar_t* p;
    S.alpha = 95; S.topmost = 1; S.remind_on = 0; S.remind_min = 10; S.fontsize = 15;
    S.color = RGB(240, 240, 240); S.settings_open = 1;
    S.voice_on = 1; S.voice_vol = 55; S.voice_rate = 0; S.voice_id[0] = 0;
    S.remind_fontsize = 96;
    wcscpy(S.prefix, L"/地图"); wcscpy(S.fontname, L"Microsoft YaHei UI");
    wcscpy(S.remind_text, L"休息一下，喝口水~");
    S.x = 60; S.y = 60; S.w = 620; S.h = 480;
    read_utf8(g_setPath, buf, 2048);
    p = buf;
    while (*p) {
        wchar_t* nl = wcschr(p, L'\n'); wchar_t* eq;
        if (nl) *nl = 0;
        eq = wcschr(p, L'=');
        if (eq) {
            *eq = 0;
            wchar_t* v = eq + 1;
            int vlen = (int)wcslen(v); if (vlen && v[vlen - 1] == L'\r') v[vlen - 1] = 0;
            if (!wcscmp(p, L"alpha")) S.alpha = atoi_w(v);
            else if (!wcscmp(p, L"topmost")) S.topmost = atoi_w(v);
            else if (!wcscmp(p, L"remind_on")) S.remind_on = atoi_w(v);
            else if (!wcscmp(p, L"remind_min")) S.remind_min = atoi_w(v);
            else if (!wcscmp(p, L"fontsize")) S.fontsize = atoi_w(v);
            else if (!wcscmp(p, L"x")) S.x = atoi_w(v);
            else if (!wcscmp(p, L"y")) S.y = atoi_w(v);
            else if (!wcscmp(p, L"w")) S.w = atoi_w(v);
            else if (!wcscmp(p, L"h")) S.h = atoi_w(v);
            else if (!wcscmp(p, L"color")) S.color = (COLORREF)atoi_w(v);
            else if (!wcscmp(p, L"settings_open")) S.settings_open = atoi_w(v);
            else if (!wcscmp(p, L"remind_fontsize")) S.remind_fontsize = atoi_w(v);
            else if (!wcscmp(p, L"voice_on")) S.voice_on = atoi_w(v);
            else if (!wcscmp(p, L"voice_vol")) S.voice_vol = atoi_w(v);
            else if (!wcscmp(p, L"voice_rate")) S.voice_rate = atoi_w(v);
            else if (!wcscmp(p, L"voice_id")) { wcsncpy(S.voice_id, v, 511); S.voice_id[511] = 0; }
            else if (!wcscmp(p, L"prefix")) { wcsncpy(S.prefix, v, 95); S.prefix[95] = 0; }
            else if (!wcscmp(p, L"fontname")) { wcsncpy(S.fontname, v, 63); S.fontname[63] = 0; }
            else if (!wcscmp(p, L"remind_text")) { wcsncpy(S.remind_text, v, 255); S.remind_text[255] = 0; }
        }
        if (!nl) break;
        p = nl + 1;
    }
    if (S.alpha < 20) S.alpha = 20; if (S.alpha > 100) S.alpha = 100;
    if (S.fontsize < 9) S.fontsize = 9; if (S.fontsize > 48) S.fontsize = 48;
    if (S.remind_min < 1) S.remind_min = 1;
    if (S.remind_fontsize < 20) S.remind_fontsize = 20; if (S.remind_fontsize > 300) S.remind_fontsize = 300;
    if (S.voice_vol < 0) S.voice_vol = 0; if (S.voice_vol > 100) S.voice_vol = 100;
    if (S.voice_rate < -10) S.voice_rate = -10; if (S.voice_rate > 10) S.voice_rate = 10;
    if (S.w < 590) S.w = 590; if (S.h < 300) S.h = 300;
    if (S.x < -50) S.x = 0; if (S.y < -50) S.y = 0;
    if (!S.fontname[0]) wcscpy(S.fontname, L"Microsoft YaHei UI");
    /* migrate old english/space channel values -> CN channel names */
    {
        int l = (int)wcslen(S.prefix);
        while (l > 0 && (S.prefix[l - 1] == L' ' || S.prefix[l - 1] == L'\t')) S.prefix[--l] = 0;
        if (!wcscmp(S.prefix, L"/s") || !wcscmp(S.prefix, L"/say")) wcscpy(S.prefix, L"/说");
        else if (!wcsncmp(S.prefix, L"/m", 2)) wcscpy(S.prefix, L"/地图");
        else if (!wcsncmp(S.prefix, L"/p", 2)) wcscpy(S.prefix, L"/队伍");
        else if (!wcsncmp(S.prefix, L"/g", 2)) wcscpy(S.prefix, L"/公会");
        else if (!wcsncmp(S.prefix, L"/d", 2)) wcscpy(S.prefix, L"/团队");
        else if (!wcsncmp(S.prefix, L"/w", 2)) wcscpy(S.prefix, L"/私聊");
        if (!S.prefix[0]) wcscpy(S.prefix, L"/地图");
    }
}
static void save_settings(void) {
    wchar_t buf[2048]; int n = 0;
    n += wsprintfW(buf + n, L"alpha=%d\r\ntopmost=%d\r\nremind_on=%d\r\nremind_min=%d\r\nfontsize=%d\r\n",
                   S.alpha, S.topmost, S.remind_on, S.remind_min, S.fontsize);
    n += wsprintfW(buf + n, L"x=%d\r\ny=%d\r\nw=%d\r\nh=%d\r\nsettings_open=%d\r\ncolor=%d\r\n",
                   S.x, S.y, S.w, S.h, S.settings_open, (int)S.color);
    n += wsprintfW(buf + n, L"remind_fontsize=%d\r\nvoice_on=%d\r\nvoice_vol=%d\r\nvoice_rate=%d\r\n", S.remind_fontsize, S.voice_on, S.voice_vol, S.voice_rate);
    n += wsprintfW(buf + n, L"prefix=%s\r\nfontname=%s\r\nremind_text=%s\r\nvoice_id=%s\r\n", S.prefix, S.fontname, S.remind_text, S.voice_id);
    buf[2047] = 0;
    write_utf8(g_setPath, buf);
}
static int read_file_bytes(const wchar_t* path, char** out, int* outlen) {
    HANDLE h = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, 0, OPEN_EXISTING, 0, 0);
    DWORD sz, rd; char* b;
    if (h == INVALID_HANDLE_VALUE) return 0;
    sz = GetFileSize(h, 0); if (sz > 4 * 1024 * 1024) { CloseHandle(h); return 0; }
    b = (char*)malloc(sz + 1);
    if (!b) { CloseHandle(h); return 0; }
    if (!ReadFile(h, b, sz, &rd, 0)) rd = 0;
    CloseHandle(h); b[rd] = 0; *out = b; *outlen = (int)rd; return 1;
}
static int write_file_bytes(const wchar_t* path, const char* data, int len) {
    HANDLE h = CreateFileW(path, GENERIC_WRITE, 0, 0, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, 0);
    DWORD wr; if (h == INVALID_HANDLE_VALUE) return 0;
    WriteFile(h, data, len, &wr, 0); CloseHandle(h); return 1;
}
typedef struct { char* data; int len, cap, pos; } SBUF;
static DWORD rtf_out_cb(DWORD_PTR cookie, BYTE* pb, LONG cb, LONG* pcb) {
    SBUF* b = (SBUF*)cookie;
    if (b->len + cb > b->cap) {
        int nc = (b->len + cb) * 2 + 4096; char* nd = (char*)realloc(b->data, nc);
        if (!nd) { *pcb = 0; return 1; }
        b->data = nd; b->cap = nc;
    }
    memcpy(b->data + b->len, pb, cb); b->len += cb; *pcb = cb; return 0;
}
static DWORD rtf_in_cb(DWORD_PTR cookie, BYTE* pb, LONG cb, LONG* pcb) {
    SBUF* b = (SBUF*)cookie;
    int n = b->len - b->pos; if (n > cb) n = cb; if (n < 0) n = 0;
    memcpy(pb, b->data + b->pos, n); b->pos += n; *pcb = n; return 0;
}
static void save_rtf(void) {
    SBUF b; EDITSTREAM_T es; wchar_t path[700]; int r;
    if (!g_rich) return;
    ZeroMemory(&b, sizeof(b)); ZeroMemory(&es, sizeof(es));
    es.dwCookie = (DWORD_PTR)&b; es.pfnCallback = (void*)rtf_out_cb;
    r = (int)SendMessageW(g_edit, EM_STREAMOUT, SF_RTF, (LPARAM)&es);
    if (r && b.data) { wsprintfW(path, L"%s\\notes.rtf", g_dir); write_file_bytes(path, b.data, b.len); }
    if (b.data) free(b.data);
}
static int load_rtf(void) {
    char* d = 0; int n = 0; SBUF b; EDITSTREAM_T es; wchar_t path[700];
    wsprintfW(path, L"%s\\notes.rtf", g_dir);
    if (!read_file_bytes(path, &d, &n) || n <= 0) { if (d) free(d); return 0; }
    ZeroMemory(&b, sizeof(b)); b.data = d; b.len = n; b.pos = 0;
    ZeroMemory(&es, sizeof(es)); es.dwCookie = (DWORD_PTR)&b; es.pfnCallback = (void*)rtf_in_cb;
    SendMessageW(g_edit, EM_STREAMIN, SF_RTF, (LPARAM)&es);
    free(d); return 1;
}
static void nlog(const char* s) { if (g_api && g_api->Log) g_api->Log(LOGL_INFO, "NoteX", s); }

static void save_notes(void) {
    int len = GetWindowTextLengthW(g_edit);
    wchar_t* t = (wchar_t*)malloc((len + 2) * sizeof(wchar_t));
    if (!t) return;
    GetWindowTextW(g_edit, t, len + 1);
    write_utf8(g_notesPath, t);
    free(t); g_dirty = 0;
}

static void save_backup(void) {
    SYSTEMTIME st; wchar_t dir[700], path[760], ts[64];
    int len = GetWindowTextLengthW(g_edit);
    wchar_t* t = (wchar_t*)malloc((len + 2) * sizeof(wchar_t));
    if (!t) return;
    GetWindowTextW(g_edit, t, len + 1);
    wsprintfW(dir, L"%s\\backup", g_dir);
    CreateDirectoryW(dir, 0);
    GetLocalTime(&st);
    wsprintfW(ts, L"%04d%02d%02d_%02d%02d%02d", st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    wsprintfW(path, L"%s\\notes_%s.txt", dir, ts);
    write_utf8(path, t);
    free(t);
}

/* ---------- helpers ---------- */
static int g_alphaApplied = -1;
static void apply_alpha(void) {
    LONG_PTR ex;
    if (g_alphaApplied == S.alpha) return;
    g_alphaApplied = S.alpha;
    ex = GetWindowLongPtrW(g_wnd, GWL_EXSTYLE);
    if (S.alpha >= 100) {
        /* opaque: drop WS_EX_LAYERED (less flicker over the game) */
        if (ex & WS_EX_LAYERED) SetWindowLongPtrW(g_wnd, GWL_EXSTYLE, ex & ~WS_EX_LAYERED);
        return;
    }
    if (!(ex & WS_EX_LAYERED)) SetWindowLongPtrW(g_wnd, GWL_EXSTYLE, ex | WS_EX_LAYERED);
    SetLayeredWindowAttributes(g_wnd, 0, (BYTE)(S.alpha * 255 / 100), LWA_ALPHA);
}
static void apply_topmost(void) {
    /* keep NoteX above the game; skip if already topmost to avoid flicker */
    if (!g_wnd) return;
    if (!(GetWindowLongPtrW(g_wnd, GWL_EXSTYLE) & 0x00000008L) /*WS_EX_TOPMOST*/)
        SetWindowPos(g_wnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
}
static void make_fonts(void) {
    if (g_font) DeleteObject(g_font);
    if (g_fontsmall) DeleteObject(g_fontsmall);
    g_font = CreateFontW(-S.fontsize * 96 / 72, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, S.fontname);
    g_fontsmall = CreateFontW(-13, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 0, 0, L"Microsoft YaHei UI");
    {
        HWND ctrls[] = { g_save, g_settings, g_send, g_channel, g_fontcb, g_fs, g_color, g_alpha, g_topmost,
                         g_ron, g_rmin, g_rtext, g_l_font, g_l_fs, g_l_alpha, g_l_chan, g_l_rmin, g_l_rtext,
                         g_voice, g_vol, g_rate, g_voicecb, g_l_vol, g_l_rate, g_l_voice, g_rfont, g_l_rfont };
        int i; for (i = 0; i < (int)(sizeof(ctrls) / sizeof(ctrls[0])); i++)
            if (ctrls[i]) SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_fontsmall, TRUE);
    }
    if (g_brush) DeleteObject(g_brush);
    g_brush = CreateSolidBrush(RGB(20, 22, 28));
}
static void show_settings_row(int show) {
    HWND row[] = { g_l_font, g_fontcb, g_l_fs, g_fs, g_color, g_l_alpha, g_alpha, g_topmost,
                   g_ron, g_rmin, g_l_rmin, g_l_rtext, g_rtext,
                   g_voice, g_l_vol, g_vol, g_l_rate, g_rate, g_l_voice, g_voicecb, g_l_rfont, g_rfont };
    int i;
    for (i = 0; i < (int)(sizeof(row) / sizeof(row[0])); i++)
        if (row[i]) ShowWindow(row[i], show ? SW_SHOW : SW_HIDE);
}
static void layout(void) {
    RECT rc; int W, H, top;
    GetClientRect(g_wnd, &rc); W = rc.right; H = rc.bottom;
    /* row 1: always visible */
    MoveWindow(g_save, 8, 6, 60, 26, TRUE);
    MoveWindow(g_settings, 72, 6, 54, 26, TRUE);
    MoveWindow(g_send, 130, 6, 70, 26, TRUE);
    MoveWindow(g_l_chan, 208, 12, 32, 20, TRUE);
    MoveWindow(g_channel, 242, 6, 200, 240, TRUE);
    /* row 2 / row 3: settings (show/hide) */
    MoveWindow(g_l_font, 8, 44, 30, 20, TRUE);
    MoveWindow(g_fontcb, 38, 38, 106, 180, TRUE);
    MoveWindow(g_l_fs, 150, 44, 30, 20, TRUE);
    MoveWindow(g_fs, 182, 38, 36, 24, TRUE);
    MoveWindow(g_color, 224, 38, 48, 26, TRUE);
    MoveWindow(g_l_alpha, 278, 44, 30, 20, TRUE);
    MoveWindow(g_alpha, 310, 38, 36, 24, TRUE);
    MoveWindow(g_topmost, 352, 40, 54, 24, TRUE);
    MoveWindow(g_ron, 408, 40, 54, 24, TRUE);
    MoveWindow(g_rmin, 464, 38, 34, 24, TRUE);
    MoveWindow(g_l_rmin, 500, 44, 30, 20, TRUE);
    MoveWindow(g_l_rtext, 8, 72, 56, 20, TRUE);
    MoveWindow(g_rtext, 66, 66, W - 74 - 120, 24, TRUE);
    MoveWindow(g_l_rfont, W - 124, 72, 56, 20, TRUE);
    MoveWindow(g_rfont, W - 66, 66, 44, 24, TRUE);
    MoveWindow(g_voice, 8, 100, 54, 24, TRUE);
    MoveWindow(g_l_vol, 66, 106, 30, 20, TRUE);
    MoveWindow(g_vol, 98, 100, 40, 24, TRUE);
    MoveWindow(g_l_rate, 144, 106, 30, 20, TRUE);
    MoveWindow(g_rate, 176, 100, 40, 24, TRUE);
    MoveWindow(g_l_voice, 222, 106, 30, 20, TRUE);
    MoveWindow(g_voicecb, 254, 100, W - 262, 200, TRUE);
    show_settings_row(S.settings_open);
    top = S.settings_open ? 132 : 40;
    MoveWindow(g_edit, 8, top, W - 16, H - top - 26, TRUE);
    if (GetDlgItem(g_wnd, IDC_WHINT)) MoveWindow(GetDlgItem(g_wnd, IDC_WHINT), 8, H - 22, W - 16, 20, TRUE);
}
static void update_hint(const wchar_t* msg) {
    wchar_t hint[300]; int len = GetWindowTextLengthW(g_edit);
    if (msg && msg[0]) wsprintfW(hint, L"%s · 字符 %d", msg, len);
    else wsprintfW(hint, L"选中文本=只发选中 · 未选=发全部 · 字符 %d · 字号 %d · 透明 %d%%",
                   len, S.fontsize, S.alpha);
    hint[299] = 0;
    SetDlgItemTextW(g_wnd, IDC_WHINT, hint);
}
static void pull_ui_into_settings(void) {
    wchar_t b[256];
    GetDlgItemTextW(g_wnd, IDC_ALPHA, b, 32); S.alpha = atoi_w(b);
    GetDlgItemTextW(g_wnd, IDC_FONTSIZE, b, 32); S.fontsize = atoi_w(b);
    GetDlgItemTextW(g_wnd, IDC_RMIN, b, 32); S.remind_min = atoi_w(b);
    GetDlgItemTextW(g_wnd, IDC_CHANNEL, b, 96); wcsncpy(S.prefix, b, 95); S.prefix[95] = 0;
    GetDlgItemTextW(g_wnd, IDC_FONT, b, 64); if (b[0]) { wcsncpy(S.fontname, b, 63); S.fontname[63] = 0; }
    GetDlgItemTextW(g_wnd, IDC_RTEXT, b, 256); wcsncpy(S.remind_text, b, 255); S.remind_text[255] = 0;
    if (S.alpha < 20) S.alpha = 20; if (S.alpha > 100) S.alpha = 100;
    if (S.fontsize < 9) S.fontsize = 9; if (S.fontsize > 48) S.fontsize = 48;
    if (S.remind_min < 1) S.remind_min = 1;
    S.remind_on = (SendMessageW(g_ron, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
    S.topmost = (SendMessageW(g_topmost, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
    GetDlgItemTextW(g_wnd, IDC_RFONT, b, 32); S.remind_fontsize = atoi_w(b);
    if (S.remind_fontsize < 20) S.remind_fontsize = 20; if (S.remind_fontsize > 300) S.remind_fontsize = 300;
    GetDlgItemTextW(g_wnd, IDC_VOLUME, b, 32); S.voice_vol = atoi_w(b);
    GetDlgItemTextW(g_wnd, IDC_RATE, b, 32); S.voice_rate = atoi_w(b);
    if (S.voice_vol < 0) S.voice_vol = 0; if (S.voice_vol > 100) S.voice_vol = 100;
    if (S.voice_rate < -10) S.voice_rate = -10; if (S.voice_rate > 10) S.voice_rate = 10;
    S.voice_on = (SendMessageW(g_voice, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
    {
        LRESULT vi = SendMessageW(g_voicecb, CB_GETCURSEL, 0, 0);
        if (vi >= 0 && vi < g_voiceCount) wcsncpy(S.voice_id, g_voiceIds[vi], 511);
    }
}
static void push_settings_into_ui(void) {
    wchar_t b[64];
    g_suppress = 1;
    {
        LRESULT idx = SendMessageW(g_channel, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)S.prefix);
        SendMessageW(g_channel, CB_SETCURSEL, (WPARAM)idx, 0);
    }
    {
        LRESULT idx = SendMessageW(g_fontcb, CB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)S.fontname);
        if (idx == CB_ERR) { idx = SendMessageW(g_fontcb, CB_ADDSTRING, 0, (LPARAM)S.fontname); }
        SendMessageW(g_fontcb, CB_SETCURSEL, (WPARAM)idx, 0);
    }
    SetDlgItemTextW(g_wnd, IDC_RTEXT, S.remind_text);
    wsprintfW(b, L"%d", S.alpha); b[63] = 0; SetDlgItemTextW(g_wnd, IDC_ALPHA, b);
    wsprintfW(b, L"%d", S.fontsize); b[63] = 0; SetDlgItemTextW(g_wnd, IDC_FONTSIZE, b);
    wsprintfW(b, L"%d", S.remind_min); b[63] = 0; SetDlgItemTextW(g_wnd, IDC_RMIN, b);
    SendMessageW(g_ron, BM_SETCHECK, S.remind_on ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_topmost, BM_SETCHECK, S.topmost ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_voice, BM_SETCHECK, S.voice_on ? BST_CHECKED : BST_UNCHECKED, 0);
    wsprintfW(b, L"%d", S.remind_fontsize); b[63] = 0; SetDlgItemTextW(g_wnd, IDC_RFONT, b);
    wsprintfW(b, L"%d", S.voice_vol); b[63] = 0; SetDlgItemTextW(g_wnd, IDC_VOLUME, b);
    wsprintfW(b, L"%d", S.voice_rate); b[63] = 0; SetDlgItemTextW(g_wnd, IDC_RATE, b);
    {
        int vi, sel = 0;
        for (vi = 1; vi < g_voiceCount; vi++) if (!wcscmp(g_voiceIds[vi], S.voice_id)) { sel = vi; break; }
        SendMessageW(g_voicecb, CB_SETCURSEL, (WPARAM)sel, 0);
    }
    g_suppress = 0;
}

static int has_selection(void) {
    if (g_rich) { CHARRANGE_T cr; SendMessageW(g_edit, EM_EXGETSEL, 0, (LPARAM)&cr); return cr.cpMax > cr.cpMin; }
    { DWORD dd = (DWORD)SendMessageW(g_edit, EM_GETSEL, 0, 0); return HIWORD(dd) > LOWORD(dd); }
}
static void apply_default_format_all(void) {
    CHARFORMATW_T cf;
    if (!g_rich) return;
    ZeroMemory(&cf, sizeof(cf)); cf.cbSize = sizeof(cf);
    cf.dwMask = CFM_FACE | CFM_SIZE | CFM_COLOR;
    cf.yHeight = S.fontsize * 20; cf.crTextColor = RGB(240, 240, 240);
    wcsncpy(cf.szFaceName, S.fontname, 31);
    SendMessageW(g_edit, EM_SETCHARFORMAT, SCF_ALL, (LPARAM)&cf);
}
static void apply_sel_font(void) {
    CHARFORMATW_T cf;
    if (!g_rich) return;
    if (!has_selection()) { update_hint(L"先选中要改的文字"); return; }
    ZeroMemory(&cf, sizeof(cf)); cf.cbSize = sizeof(cf);
    cf.dwMask = CFM_FACE | CFM_SIZE;
    cf.yHeight = S.fontsize * 20;
    wcsncpy(cf.szFaceName, S.fontname, 31);
    SendMessageW(g_edit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
    update_hint(L"已应用到选中文字");
}
static void apply_sel_color(void) {
    CHARFORMATW_T cf;
    if (!g_rich) return;
    if (!has_selection()) { update_hint(L"先选中要改的文字"); return; }
    ZeroMemory(&cf, sizeof(cf)); cf.cbSize = sizeof(cf);
    cf.dwMask = CFM_COLOR; cf.crTextColor = S.color;
    SendMessageW(g_edit, EM_SETCHARFORMAT, SCF_SELECTION, (LPARAM)&cf);
    update_hint(L"颜色已应用到选中文字");
}

/* ---------- send to game chat ---------- */
static int set_clipboard_text(const wchar_t* txt) {
    int len = (int)wcslen(txt) + 1;
    HGLOBAL h;
    if (!OpenClipboard(g_wnd)) return 0;
    EmptyClipboard();
    h = GlobalAlloc(GMEM_MOVEABLE, len * sizeof(wchar_t));
    if (h) {
        wchar_t* m = (wchar_t*)GlobalLock(h);
        if (m) { memcpy(m, txt, len * sizeof(wchar_t)); GlobalUnlock(h); }
        SetClipboardData(CF_UNICODETEXT, h);
    }
    CloseClipboard();
    return h != 0;
}
static void tap_key(WORD vk) {
    INPUT in; ZeroMemory(&in, sizeof(in));
    in.type = INPUT_KEYBOARD; in.ki.wVk = vk; in.ki.wScan = (WORD)MapVirtualKeyA(vk, 0);
    SendInput(1, &in, sizeof(INPUT)); Sleep(90);
    in.ki.dwFlags = KEYEVENTF_KEYUP; SendInput(1, &in, sizeof(INPUT));
    Sleep(30);
}
static void send_vk_down_up(WORD vk, WORD sc) {
    INPUT in; ZeroMemory(&in, sizeof(in));
    in.type = INPUT_KEYBOARD; in.ki.wVk = vk; in.ki.wScan = sc;
    SendInput(1, &in, sizeof(INPUT));
}
static void send_vk_up(WORD vk, WORD sc) {
    INPUT in; ZeroMemory(&in, sizeof(in));
    in.type = INPUT_KEYBOARD; in.ki.wVk = vk; in.ki.wScan = sc; in.ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(1, &in, sizeof(INPUT));
}
static void paste_ctrl_v(void) {
    WORD scCtrl = (WORD)MapVirtualKeyA(VK_CONTROL, 0), scV = (WORD)MapVirtualKeyA(0x56, 0);
    send_vk_down_up(VK_CONTROL, scCtrl); Sleep(60);
    send_vk_down_up(0x56, scV); Sleep(90);
    send_vk_up(0x56, scV); Sleep(40);
    send_vk_up(VK_CONTROL, scCtrl); Sleep(30);
}

static void send_to_game(void) {
    int len = GetWindowTextLengthW(g_edit);
    wchar_t* t = (wchar_t*)malloc((len + 256) * sizeof(wchar_t));
    wchar_t* out = (wchar_t*)malloc((len + 512) * sizeof(wchar_t));
    wchar_t chan[128]; wchar_t* sp; int n = 0, i;
    int s0, e0;
    HWND gw, fg;
    if (!t || !out) { free(t); free(out); return; }
    GetWindowTextW(g_edit, t, len + 1);
    if (g_rich) {
        /* RichEdit cp positions count a paragraph break as ONE char, but WM_GETTEXT gives CRLF.
           Normalize to CR-only so our indexing matches EM_EXGETSEL cpMin/cpMax. */
        int r = 0, w = 0;
        while (t[r]) {
            if (t[r] == L'\r' && t[r + 1] == L'\n') { t[w++] = L'\r'; r += 2; }
            else t[w++] = t[r++];
        }
        t[w] = 0; len = w;
    }
    if (g_rich) { CHARRANGE_T cr; SendMessageW(g_edit, EM_EXGETSEL, 0, (LPARAM)&cr); s0 = cr.cpMin; e0 = cr.cpMax; }
    else { DWORD dd = (DWORD)SendMessageW(g_edit, EM_GETSEL, 0, 0); s0 = LOWORD(dd); e0 = HIWORD(dd); }
    if (e0 <= s0) { s0 = 0; e0 = len; }          /* no selection -> send all */
    if (e0 > len) e0 = len;
    if (s0 > len) s0 = len;
    /* channel command: first token of the channel combo text */
    GetDlgItemTextW(g_wnd, IDC_CHANNEL, chan, 128);
    for (sp = chan; *sp == L' '; sp++) ;
    { wchar_t* q = sp; while (*q && *q != L' ' && *q != L'\t') q++; *q = 0; }
    if (sp[0]) { for (i = 0; sp[i]; i++) out[n++] = sp[i]; out[n++] = L' '; }
    /* copy selected range, converting newlines to spaces */
    for (i = s0; i < e0; i++) {
        wchar_t c = t[i];
        if (c == L'\r' || c == L'\n') { if (n > 0 && out[n - 1] != L' ') out[n++] = L' '; }
        else out[n++] = c;
    }
    while (n > 0 && out[n - 1] == L' ') n--;
    out[n] = 0;
    if (n == 0) { free(t); free(out); return; }

    nlog("send: begin");
    gw = FindWindowW(L"ArenaNet_Gr_Window_Class", NULL);
    if (gw) { SetForegroundWindow(gw); Sleep(250); }
    fg = GetForegroundWindow();
    { char lb[128]; wsprintfA(lb, "send: gw=%ld fg=%ld match=%d", (long)(long long)gw, (long)(long long)fg, (int)(fg == gw)); nlog(lb); }

    tap_key(VK_RETURN);              /* open chat input */
    Sleep(350);
    if (set_clipboard_text(out)) {   /* paste text */
        nlog("send: clipboard ok, paste");
        paste_ctrl_v();
        Sleep(350);
    } else {
        nlog("send: clipboard FAILED, unicode fallback");
        for (i = 0; out[i]; i++) {
            INPUT in; ZeroMemory(&in, sizeof(in));
            in.type = INPUT_KEYBOARD; in.ki.wVk = 0; in.ki.wScan = out[i];
            in.ki.dwFlags = KEYEVENTF_UNICODE;
            SendInput(1, &in, sizeof(INPUT));
            in.ki.dwFlags = KEYEVENTF_UNICODE | KEYEVENTF_KEYUP;
            SendInput(1, &in, sizeof(INPUT));
            Sleep(5);
        }
    }
    tap_key(VK_RETURN);              /* send */
    Sleep(200);
    nlog("send: done");
    free(t); free(out);
    update_hint(L"已发送");
}

static void pick_color(void) {
    COLORREF cust[16]; CHOOSECOLORW_T cc; int i;
    for (i = 0; i < 16; i++) cust[i] = RGB(255, 255, 255);
    ZeroMemory(&cc, sizeof(cc));
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = g_wnd;
    cc.rgbResult = S.color;
    cc.lpCustColors = cust;
    cc.Flags = CC_RGBINIT | CC_FULLOPEN;
    if (ChooseColorW(&cc)) { S.color = cc.rgbResult; apply_sel_color(); save_settings(); InvalidateRect(g_edit, 0, TRUE); }
}

/* ---------- SAPI voice (in-process COM) ---------- */
static void* g_spVoice = 0;
static wchar_t g_voiceApplied[512] = L"";
static void speak_now(const wchar_t* text) {
    HRESULT hr;
    if (!text || !text[0]) return;
    if (!g_spVoice) {
        hr = CoInitializeEx(0, 0x2);
        hr = CoCreateInstance(&g_CLSID_SpVoice, 0, 23, &g_IID_ISpVoice, &g_spVoice);
        if (hr != 0) { g_spVoice = 0; return; }
        g_voiceApplied[0] = 0;
    }
    {
        void** vt = *(void***)g_spVoice;
        {
            const wchar_t* useId = S.voice_id[0] ? S.voice_id : g_autoVoiceId;
            if (useId[0] && wcscmp(g_voiceApplied, useId)) {
                void* tok = 0;
                if (CoCreateInstance(&g_CLSID_SpObjectToken, 0, 23, &g_IID_ISpObjectToken, &tok) == 0 && tok) {
                    void** tv = *(void***)tok;
                    HRESULT (*SetId)(void*, const wchar_t*, const wchar_t*, int) = (void*)tv[15];
                    if (SetId(tok, 0, useId, 0) == 0) {
                        HRESULT (*SetVoice)(void*, void*) = (void*)vt[18];
                        if (SetVoice(g_spVoice, tok) == 0) wcsncpy(g_voiceApplied, useId, 511);
                    }
                    ((ULONG (*)(void*))tv[2])(tok);
                }
            }
        }
        ((HRESULT (*)(void*, LONG))vt[30])(g_spVoice, (LONG)S.voice_vol);
        ((HRESULT (*)(void*, LONG))vt[28])(g_spVoice, (LONG)S.voice_rate);
        ((HRESULT (*)(void*, const wchar_t*, DWORD, void*))vt[20])(g_spVoice, text, 3, 0);
    }
}
static void populate_voices(void) {
    HKEY hk;
    g_voiceCount = 0;
    g_voiceIds[0][0] = 0;
    add_combo_item(g_voicecb, L"系统默认");
    g_voiceCount = 1;
    if (RegOpenKeyExW((HKEY)0x80000002, L"SOFTWARE\\Microsoft\\Speech\\Voices\\Tokens", 0, 0x20019, &hk) == 0) {
        DWORD idx = 0;
        for (;;) {
            wchar_t sub[256], disp[256]; DWORD len = 256;
            HKEY hk2; DWORD sz = 512; DWORD type = 0;
            LONG r;
            if (idx >= 31) break;
            r = RegEnumKeyExW(hk, idx, sub, &len, 0, 0, 0, 0);
            if (r != 0) break;
            if (RegOpenKeyExW(hk, sub, 0, 0x20019, &hk2) == 0) {
                if (RegQueryValueExW(hk2, 0, 0, &type, (BYTE*)disp, &sz) != 0 || !disp[0]) wcsncpy(disp, sub, 255);
                RegCloseKey(hk2);
            } else { wcsncpy(disp, sub, 255); }
            wsprintfW(g_voiceIds[g_voiceCount], L"HKEY_LOCAL_MACHINE\\SOFTWARE\\Microsoft\\Speech\\Voices\\Tokens\\%s", sub);
            add_combo_item(g_voicecb, disp);
            if (!g_autoVoiceId[0] && (wcsstr(disp, L"Huihui") || wcsstr(disp, L"Chinese") || wcsstr(disp, L"中文") || wcsstr(disp, L"Yaoyao") || wcsstr(disp, L"Kangkang"))) {
                wcsncpy(g_autoVoiceId, g_voiceIds[g_voiceCount], 511);
            }
            g_voiceCount++;
            idx++;
        }
        RegCloseKey(hk);
    }
}

/* ---------- reminder overlay + TTS ---------- */
static HWND g_remWnd = 0;
static wchar_t g_remText[300];
static HFONT g_remFont = 0;
static int g_remClassOk = 0;

static const char B64CH[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
static void b64_encode(const unsigned char* in, int len, char* out) {
    int i = 0, o = 0;
    while (i < len) {
        unsigned v = (unsigned)in[i] << 16;
        if (i + 1 < len) v |= (unsigned)in[i + 1] << 8;
        if (i + 2 < len) v |= in[i + 2];
        out[o++] = B64CH[(v >> 18) & 63]; out[o++] = B64CH[(v >> 12) & 63];
        out[o++] = (i + 1 < len) ? B64CH[(v >> 6) & 63] : '=';
        out[o++] = (i + 2 < len) ? B64CH[v & 63] : '=';
        i += 3;
    }
    out[o] = 0;
}
static void speak_text(const wchar_t* text) {
    wchar_t esc[300]; int i, j = 0; wchar_t ps[1200]; char b64[4096]; wchar_t cmd[4200]; wchar_t wb[4096];
    STARTUPINFOW si; PROCESS_INFORMATION pi;
    for (i = 0; text[i] && j < 280; i++) {
        if (text[i] == L'\'') { if (j < 276) esc[j++] = L'\''; esc[j++] = L'\''; }
        else esc[j++] = text[i];
    }
    esc[j] = 0;
    wsprintfW(ps, L"Add-Type -AssemblyName System.Speech; $s=New-Object System.Speech.Synthesis.SpeechSynthesizer; $s.Speak('%s')", esc);
    b64_encode((const unsigned char*)ps, (int)wcslen(ps) * 2, b64);
    MultiByteToWideChar(CP_ACP, 0, b64, -1, wb, 4096);
    wsprintfW(cmd, L"powershell.exe -NoProfile -ExecutionPolicy Bypass -WindowStyle Hidden -EncodedCommand %s", wb);
    ZeroMemory(&si, sizeof(si)); si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));
    if (CreateProcessW(0, cmd, 0, 0, FALSE, 0x08000000 /*CREATE_NO_WINDOW*/, 0, 0, &si, &pi)) {
        CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    }
}

static LRESULT CALLBACK RemindProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC hdc; RECT rc; HBRUSH bg; HFONT old;
        BeginPaint(hWnd, &ps);
        hdc = ps.hdc;
        GetClientRect(hWnd, &rc);
        bg = CreateSolidBrush(RGB(2, 2, 2));
        FillRect(hdc, &rc, bg); DeleteObject(bg);
        SetBkMode(hdc, TRANSPARENT);
        SetTextColor(hdc, RGB(255, 220, 60));
        old = (HFONT)SelectObject(hdc, g_remFont);
        DrawTextW(hdc, g_remText, -1, &rc, DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(hdc, old);
        EndPaint(hWnd, &ps);
        return 0;
    }
    case WM_ERASEBKGND: {
        HDC hdc = (HDC)wParam; RECT rc; HBRUSH bg;
        GetClientRect(hWnd, &rc);
        bg = CreateSolidBrush(RGB(2, 2, 2)); FillRect(hdc, &rc, bg); DeleteObject(bg);
        return 1;
    }
    case WM_TIMER:
        KillTimer(hWnd, 7); DestroyWindow(hWnd); return 0;
    case WM_DESTROY:
        g_remWnd = 0; return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}
static void show_reminder_overlay(const wchar_t* text, int seconds) {
    HINSTANCE hi = GetModuleHandleW(NULL);
    int sw = GetSystemMetrics(0), sh = GetSystemMetrics(1);
    int w = sw * 80 / 100, h = sh * 30 / 100, x = (sw - w) / 2, y = (sh - h) / 2 - sh / 12;
    if (!g_remClassOk) {
        WNDCLASSEXW wc; ZeroMemory(&wc, sizeof(wc)); wc.cbSize = sizeof(wc);
        wc.lpfnWndProc = RemindProc; wc.hInstance = hi; wc.hbrBackground = 0; wc.lpszClassName = L"NoteXRemindWnd";
        if (RegisterClassExW(&wc)) g_remClassOk = 1;
    }
    if (!g_remClassOk) return;
    wcsncpy(g_remText, text, 290); g_remText[290] = 0;
    if (g_remFont) DeleteObject(g_remFont);
    g_remFont = CreateFontW(-S.remind_fontsize, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, 0, 0, 1, 0, L"Microsoft YaHei UI");
    if (g_remWnd) DestroyWindow(g_remWnd);
    g_remWnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOACTIVATE,
                               L"NoteXRemindWnd", L"", WS_POPUP, x, y, w, h, 0, 0, hi, 0);
    if (!g_remWnd) return;
    SetLayeredWindowAttributes(g_remWnd, RGB(2, 2, 2), 235, 0x1 | 0x2); /* LWA_COLORKEY | LWA_ALPHA */
    ShowWindow(g_remWnd, SW_SHOW); UpdateWindow(g_remWnd);
    SetTimer(g_remWnd, 7, (UINT)seconds * 1000, 0);
}

/* ---------- window proc ---------- */
static LRESULT CALLBACK WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
    case WM_ERASEBKGND: return 1;
    case WM_NOTEX_TOGGLE: toggle_window(); return 0;
    case WM_NOTEX_QUIT: save_notes(); save_settings(); DestroyWindow(hWnd); return 0;
    case WM_SIZE:
        if (g_edit) layout();
        return 0;
    case WM_CTLCOLOREDIT: {
        HDC hdc = (HDC)wParam;
        if ((HWND)lParam == g_edit) {
            SetTextColor(hdc, S.color);
            SetBkColor(hdc, RGB(20, 22, 28));
            return (LRESULT)g_brush;
        }
        break;
    }
    case WM_TIMER:
        if (wParam == 1) {
            if (S.remind_on && S.remind_min > 0) {
                ULONGLONG now = GetTickCount64();
                if (now - g_lastRemind >= (ULONGLONG)S.remind_min * 60000) {
                    g_lastRemind = now;
                    show_reminder_overlay(S.remind_text, 8);
                    if (S.voice_on) speak_now(S.remind_text);
                    if (!PlaySoundW(L"C:\\Windows\\Media\\Windows Notify.wav", 0, SND_FILENAME | SND_ASYNC))
                        MessageBeep(MB_ICONASTERISK);
                    nlog("reminder fired");
                }
            }
        } else if (wParam == 2) {
            KillTimer(hWnd, 2);
            if (g_dirty) save_notes();
        } else if (wParam == 3) {
            apply_note_visibility();
        }
        return 0;
    case WM_COMMAND: {
        int id = LOWORD(wParam), code = HIWORD(wParam);
        if (id == IDC_SEND && code == BN_CLICKED) { send_to_game(); return 0; }
        if (id == IDC_SAVE && code == BN_CLICKED) { save_notes(); save_settings(); save_backup(); update_hint(L"已保存 + 备份"); return 0; }
        if (id == IDC_SETTINGS && code == BN_CLICKED) {
            S.settings_open = !S.settings_open; layout(); save_settings(); return 0;
        }
        if (id == IDC_COLOR && code == BN_CLICKED) { pick_color(); return 0; }
        if (id == IDC_EDIT && code == EN_CHANGE) {
            if (!g_suppress) { g_dirty = 1; SetTimer(hWnd, 2, 1500, 0); update_hint(0); }
            return 0;
        }
        if (id == IDC_FONT && code == CBN_SELCHANGE) {
            if (!g_suppress) { pull_ui_into_settings(); apply_sel_font(); save_settings(); }
            return 0;
        }
        if (id == IDC_VOICECB && code == CBN_SELCHANGE) {
            if (!g_suppress) { pull_ui_into_settings(); g_voiceApplied[0] = 0; save_settings(); }
            return 0;
        }
        if ((id == IDC_VOLUME || id == IDC_RATE || id == IDC_RFONT) && code == EN_KILLFOCUS) {
            if (!g_suppress) { pull_ui_into_settings(); save_settings(); }
            return 0;
        }
        if (id == IDC_VOICE && code == BN_CLICKED) {
            if (!g_suppress) { pull_ui_into_settings(); save_settings(); }
            return 0;
        }
        if ((id == IDC_ALPHA || id == IDC_FONTSIZE || id == IDC_RMIN) && code == EN_KILLFOCUS) {
            if (!g_suppress) {
                int oldfs = S.fontsize;
                pull_ui_into_settings();
                apply_alpha();
                if (id == IDC_FONTSIZE && S.fontsize != oldfs) apply_sel_font();
                update_hint(0); save_settings();
            }
            return 0;
        }
        if ((id == IDC_CHANNEL || id == IDC_RTEXT) && code == EN_KILLFOCUS) {
            if (!g_suppress) { pull_ui_into_settings(); save_settings(); }
            return 0;
        }
        if ((id == IDC_RON || id == IDC_TOPMOST) && code == BN_CLICKED) {
            if (!g_suppress) {
                int wasoff = !S.remind_on;
                pull_ui_into_settings();
                if (id == IDC_TOPMOST) apply_note_visibility();
                else apply_topmost();
                save_settings();
                if (id == IDC_RON && wasoff && S.remind_on) g_lastRemind = GetTickCount64();
            }
            return 0;
        }
        return 0;
    }
    case WM_CLOSE:
        save_notes(); save_settings();
        g_wanted = 0;
        ShowWindow(hWnd, SW_HIDE);
        return 0;
    case WM_DESTROY:
        save_notes(); save_settings();
        PostQuitMessage(0);
        return 0;
    case WM_ENDSESSION:
        save_notes(); save_settings();
        return 0;
    }
    return DefWindowProcW(hWnd, msg, wParam, lParam);
}

/* ---------- toggle ---------- */
static void apply_note_visibility(void) {
    DWORD pid = 0;
    HWND fg;
    if (!g_wnd) return;
    if (!g_wanted) { if (IsWindowVisible(g_wnd)) ShowWindow(g_wnd, SW_HIDE); return; }
    if (!IsWindowVisible(g_wnd)) ShowWindow(g_wnd, SW_SHOW);
    fg = GetForegroundWindow();
    if (fg) GetWindowThreadProcessId(fg, &pid);
    if (S.topmost || pid == GetCurrentProcessId()) {
        apply_topmost();                       /* keep above the game */
    } else if (GetWindowLongPtrW(g_wnd, GWL_EXSTYLE) & 0x00000008L) {
        SetWindowPos(g_wnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
    }
}
static void toggle_window(void) {
    if (!g_wnd) return;
    g_wanted = !g_wanted;
    if (g_wanted) { SetForegroundWindow(g_wnd); }
    apply_note_visibility();
}
static void keybind_handler(const char* aIdentifier, bool aIsRelease) {
    if (g_api && g_api->Log) g_api->Log(LOGL_INFO, "NoteX", aIsRelease ? "key up" : "key down");
    if (!aIsRelease && g_wnd) PostMessageW(g_wnd, WM_NOTEX_TOGGLE, 0, 0);
}

/* ---------- create UI ---------- */
static WNDPROC g_oldEditProc = 0;
static void show_edit_menu(HWND hWnd) {
    POINT pt; HMENU m; int cmd;
    GetCursorPos(&pt);
    m = CreatePopupMenu();
    if (!m) return;
    AppendMenuW(m, MF_STRING, 1, L"剪切");
    AppendMenuW(m, MF_STRING, 2, L"复制");
    AppendMenuW(m, MF_STRING, 3, L"粘贴");
    AppendMenuW(m, MF_SEPARATOR, 0, 0);
    AppendMenuW(m, MF_STRING, 4, L"全选");
    AppendMenuW(m, MF_STRING, 5, L"清空");
    SetForegroundWindow(hWnd);
    cmd = (int)TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, hWnd, 0);
    DestroyMenu(m);
    if (cmd == 1) SendMessageW(hWnd, WM_CUT, 0, 0);
    else if (cmd == 2) SendMessageW(hWnd, WM_COPY, 0, 0);
    else if (cmd == 3) SendMessageW(hWnd, WM_PASTE, 0, 0);
    else if (cmd == 4) SendMessageW(hWnd, 0x00B1 /*EM_SETSEL*/, 0, -1);
    else if (cmd == 5) { SetWindowTextW(hWnd, L""); }
}
static LRESULT CALLBACK EditSubProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_CONTEXTMENU) { show_edit_menu(hWnd); return 0; }
    if (msg == WM_RBUTTONUP) { show_edit_menu(hWnd); return 0; }
    return CallWindowProcW(g_oldEditProc, hWnd, msg, wParam, lParam);
}

static void add_combo_item(HWND cb, const wchar_t* t) {
    SendMessageW(cb, CB_ADDSTRING, 0, (LPARAM)t);
}
static void create_window(void) {
    WNDCLASSEXW wc; HINSTANCE hi = GetModuleHandleW(NULL);
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hi;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = 0;
    wc.lpszClassName = L"NoteXWnd";
    RegisterClassExW(&wc);

    g_wnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | 0x02000000L /*WS_EX_COMPOSITED*/, L"NoteXWnd", L"NoteX 游戏记事本",
                            WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_MINIMIZEBOX,
                            S.x, S.y, S.w, S.h, NULL, NULL, hi, NULL);
    if (!g_wnd) return;
    g_save = CreateWindowExW(0, L"BUTTON", L"保存", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, g_wnd, (HMENU)IDC_SAVE, hi, NULL);
    g_settings = CreateWindowExW(0, L"BUTTON", L"设置", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, g_wnd, (HMENU)IDC_SETTINGS, hi, NULL);
    g_send = CreateWindowExW(0, L"BUTTON", L"发公屏", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, g_wnd, (HMENU)IDC_SEND, hi, NULL);
    g_l_chan = CreateWindowExW(0, L"STATIC", L"频道", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_L_CHAN, hi, NULL);
    g_channel = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST, 0, 0, 0, 0, g_wnd, (HMENU)IDC_CHANNEL, hi, NULL);
    g_l_font = CreateWindowExW(0, L"STATIC", L"字体", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_L_FONT, hi, NULL);
    g_fontcb = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST, 0, 0, 0, 0, g_wnd, (HMENU)IDC_FONT, hi, NULL);
    g_l_fs = CreateWindowExW(0, L"STATIC", L"字号", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_L_FS, hi, NULL);
    g_fs = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"15", WS_CHILD | WS_VISIBLE | ES_NUMBER, 0, 0, 0, 0, g_wnd, (HMENU)IDC_FONTSIZE, hi, NULL);
    g_color = CreateWindowExW(0, L"BUTTON", L"颜色", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON, 0, 0, 0, 0, g_wnd, (HMENU)IDC_COLOR, hi, NULL);
    g_l_alpha = CreateWindowExW(0, L"STATIC", L"透明", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_L_ALPHA, hi, NULL);
    g_alpha = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"95", WS_CHILD | WS_VISIBLE | ES_NUMBER, 0, 0, 0, 0, g_wnd, (HMENU)IDC_ALPHA, hi, NULL);
    g_topmost = CreateWindowExW(0, L"BUTTON", L"置顶", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 0, 0, g_wnd, (HMENU)IDC_TOPMOST, hi, NULL);
    g_ron = CreateWindowExW(0, L"BUTTON", L"提醒", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 0, 0, g_wnd, (HMENU)IDC_RON, hi, NULL);
    g_rmin = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"10", WS_CHILD | WS_VISIBLE | ES_NUMBER, 0, 0, 0, 0, g_wnd, (HMENU)IDC_RMIN, hi, NULL);
    g_l_rmin = CreateWindowExW(0, L"STATIC", L"分钟", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_L_RMIN, hi, NULL);
    g_l_rtext = CreateWindowExW(0, L"STATIC", L"提醒文字", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_L_RTEXT, hi, NULL);
    g_rtext = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_RTEXT, hi, NULL);
    g_voice = CreateWindowExW(0, L"BUTTON", L"语音", WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX, 0, 0, 0, 0, g_wnd, (HMENU)IDC_VOICE, hi, NULL);
    g_l_vol = CreateWindowExW(0, L"STATIC", L"音量", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_L_VOL, hi, NULL);
    g_vol = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"55", WS_CHILD | WS_VISIBLE | ES_NUMBER, 0, 0, 0, 0, g_wnd, (HMENU)IDC_VOLUME, hi, NULL);
    g_l_rate = CreateWindowExW(0, L"STATIC", L"语速", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_L_RATE, hi, NULL);
    g_rate = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"0", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_RATE, hi, NULL);
    g_l_voice = CreateWindowExW(0, L"STATIC", L"音色", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_L_VOICE, hi, NULL);
    g_voicecb = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | CBS_DROPDOWNLIST, 0, 0, 0, 0, g_wnd, (HMENU)IDC_VOICECB, hi, NULL);
    g_l_rfont = CreateWindowExW(0, L"STATIC", L"提醒字号", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_L_RFONT, hi, NULL);
    g_rfont = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"96", WS_CHILD | WS_VISIBLE | ES_NUMBER, 0, 0, 0, 0, g_wnd, (HMENU)IDC_RFONT, hi, NULL);
    if (!g_msft) g_msft = LoadLibraryW(L"Msftedit.dll");
    if (g_msft) {
        g_edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"RICHEDIT50W", L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL,
                                 0, 0, 0, 0, g_wnd, (HMENU)IDC_EDIT, hi, NULL);
        if (g_edit) { g_rich = 1; SendMessageW(g_edit, EM_SETBKGNDCOLOR, 0, (LPARAM)RGB(20, 22, 28)); }
    }
    if (!g_edit) {
        g_edit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | ES_WANTRETURN | WS_VSCROLL,
                                 0, 0, 0, 0, g_wnd, (HMENU)IDC_EDIT, hi, NULL);
    }
    if (g_edit) g_oldEditProc = (WNDPROC)SetWindowLongPtrW(g_edit, -4 /*GWLP_WNDPROC*/, (LONG_PTR)EditSubProc);
    CreateWindowExW(0, L"STATIC", L"", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, g_wnd, (HMENU)IDC_WHINT, hi, NULL);

    /* combo list items */
    { const wchar_t* chans[] = { L"/公会", L"/公会1", L"/公会2", L"/公会3", L"/公会4", L"/公会5", L"/公会6",
                                  L"/说", L"/地图", L"/队伍", L"/团队", L"/战队", L"/私聊" }; int i;
      for (i = 0; i < 13; i++) add_combo_item(g_channel, chans[i]); }
    { const wchar_t* fonts[] = { L"Microsoft YaHei UI", L"微软雅黑", L"宋体", L"黑体", L"楷体", L"Consolas", L"Arial", L"Segoe UI" }; int i;
      for (i = 0; i < 8; i++) add_combo_item(g_fontcb, fonts[i]); }
    populate_voices();

    {
        g_suppress = 1;
        {
            wchar_t* nb = (wchar_t*)malloc(4 * 1024 * 1024);
            if (nb) { read_utf8(g_notesPath, nb, 4 * 1024 * 1024); SetWindowTextW(g_edit, nb); free(nb); }
            apply_default_format_all();
        }
        g_suppress = 0;
    }
    push_settings_into_ui();
    make_fonts();
    layout();
    update_hint(0);
    apply_alpha();
    apply_topmost();
    SetTimer(g_wnd, 1, 1000, 0);
    SetTimer(g_wnd, 3, 500, 0);
    g_lastRemind = GetTickCount64();
}

static DWORD WINAPI ui_thread_proc(LPVOID p) {
    MSG m;
    create_window();
    if (g_api && g_api->Log) g_api->Log(LOGL_INFO, "NoteX", g_wnd ? "window created on ui thread" : "window creation FAILED");
    while (GetMessageW(&m, 0, 0, 0) > 0) { TranslateMessage(&m); DispatchMessageW(&m); }
    return 0;
}

/* ---------- addon entry ---------- */
__declspec(dllexport) AddonDefinition_t* GetAddonDef(void) {
    ZeroMemory(&g_def, sizeof(g_def));
    g_def.Signature = 0x4E6F7445;
    g_def.APIVersion = NEXUS_API_VERSION;
    g_def.Name = "NoteX";
    g_def.Version.Major = 2; g_def.Version.Minor = 6; g_def.Version.Build = 0; g_def.Version.Revision = 0;
    g_def.Author = "jyq520";
    g_def.Description = "NoteX - in-game notepad with channel-selectable chat send, selection-only font/color, opacity, reminder (SAPI voice + big center text).";
    g_def.Load = AddonLoad;
    g_def.Unload = AddonUnload;
    g_def.Flags = AF_None;
    g_def.Provider = UP_GitHub;
    g_def.UpdateLink = "https://github.com/jyq520/NoteX";
    return &g_def;
}

__declspec(dllexport) void AddonLoad(AddonAPI_t* aApi) {
    const char* dir;
    g_api = aApi;
    dir = (aApi && aApi->Paths_GetAddonDirectory) ? aApi->Paths_GetAddonDirectory("NoteX") : 0;
    if (dir && dir[0]) {
        MultiByteToWideChar(CP_UTF8, 0, dir, -1, g_dir, 599);
    } else {
        wcscpy(g_dir, L"addons\\NoteX");
    }
    wsprintfW(g_notesPath, L"%s\\notes.txt", g_dir); g_notesPath[659] = 0;
    wsprintfW(g_setPath, L"%s\\settings.txt", g_dir); g_setPath[659] = 0;
    load_settings();
    g_uiThread = CreateThread(0, 0, ui_thread_proc, 0, 0, &g_uiTid);
    if (aApi && aApi->InputBinds_RegisterWithString)
        aApi->InputBinds_RegisterWithString("NOTEX_TOGGLE", keybind_handler, "ALT+N");
    if (aApi && aApi->Log) aApi->Log(LOGL_INFO, "NoteX", "NoteX loaded (ui thread started)");
}

__declspec(dllexport) void AddonUnload(void) {
    if (g_api && g_api->InputBinds_Deregister) g_api->InputBinds_Deregister("NOTEX_TOGGLE");
    if (g_wnd) PostMessageW(g_wnd, WM_NOTEX_QUIT, 0, 0);
    if (g_uiThread) { WaitForSingleObject(g_uiThread, 2000); CloseHandle(g_uiThread); g_uiThread = 0; }
    if (g_api && g_api->Log) g_api->Log(LOGL_INFO, "NoteX", "NoteX unloaded");
    g_api = 0;
}
