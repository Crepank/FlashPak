/*
 * FlashPak Mod Manager - Windows program
 * Version 1.0
 *
 * Build: see program/build.sh
 */

#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <stdio.h>
#include <string.h>

#define ID_DEVICE_COMBO   101
#define ID_PARTITION_EDIT 102
#define ID_BTN_DOWNLOAD   103
#define ID_BTN_CHOOSE     104
#define ID_BTN_FLASH      105
#define ID_BTN_RELEASES   106
#define ID_LOG_EDIT       107
#define ID_FILE_LABEL     108

static const wchar_t *APP_TITLE = L"FlashPak Mod Manager";
static const wchar_t *RELEASES_URL = L"https://github.com/Crepank/FlashPak/releases";
static const wchar_t *DEVICE_NAMES[] = { L"Xiaomi Redmi Note 8T", L"Xiaomi 15T Pro" };
static const wchar_t *DEVICE_URLS[] = {
    L"https://github.com/Crepank/FlashPak/raw/refs/heads/main/Xiaomi/Redmi%20Note%208t.img",
    L"https://github.com/Crepank/FlashPak/raw/refs/heads/main/Xiaomi/Xiaomi%2015T%20Pro.img"
};
#define DEVICE_COUNT (int)(sizeof(DEVICE_NAMES) / sizeof(DEVICE_NAMES[0]))

static HWND g_hwnd, g_device, g_partition, g_log, g_file_label;
static wchar_t g_image_path[MAX_PATH] = L"";

static void log_line(const wchar_t *text) {
    int len = GetWindowTextLengthW(g_log);
    SendMessageW(g_log, EM_SETSEL, (WPARAM)len, (LPARAM)len);
    SendMessageW(g_log, EM_REPLACESEL, FALSE, (LPARAM)text);
    SendMessageW(g_log, EM_REPLACESEL, FALSE, (LPARAM)L"\r\n");
}

/* Run a command and add its output to the log. Returns the exit code, or -1. */
static int run_command(const wchar_t *cmd, int show_output) {
    FILE *pipe = _wpopen(cmd, L"r");
    if (!pipe) {
        log_line(L"Error: cannot run command.");
        return -1;
    }
    char buf[1024];
    while (fgets(buf, sizeof(buf), pipe)) {
        int n = (int)strlen(buf);
        while (n > 0 && (buf[n - 1] == '\n' || buf[n - 1] == '\r')) buf[--n] = 0;
        if (n == 0) continue;
        if (!show_output) continue;
        wchar_t wbuf[1024];
        MultiByteToWideChar(CP_UTF8, 0, buf, -1, wbuf, 1024);
        log_line(wbuf);
    }
    return _pclose(pipe);
}

static int has_fastboot(void) {
    wchar_t found[MAX_PATH];
    return SearchPathW(NULL, L"fastboot.exe", NULL, MAX_PATH, found, NULL) > 0;
}

static void open_url(const wchar_t *url) {
    ShellExecuteW(NULL, L"open", url, NULL, NULL, SW_SHOWNORMAL);
}

static void on_download(void) {
    int sel = (int)SendMessageW(g_device, CB_GETCURSEL, 0, 0);
    if (sel < 0 || sel >= DEVICE_COUNT) sel = 0;
    log_line(L"Opening firmware download in your browser...");
    open_url(DEVICE_URLS[sel]);
}

static void on_choose(void) {
    wchar_t file[MAX_PATH] = L"";
    OPENFILENAMEW ofn;
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = GetActiveWindow();
    ofn.lpstrFilter = L"Firmware image (*.img)\0*.img\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = file;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    if (GetOpenFileNameW(&ofn)) {
        wcsncpy(g_image_path, file, MAX_PATH - 1);
        g_image_path[MAX_PATH - 1] = 0;
        SetWindowTextW(g_file_label, g_image_path);
        log_line(L"Image selected.");
    }
}

static void on_flash(void) {
    wchar_t partition[64];
    GetWindowTextW(g_partition, partition, 64);

    if (g_image_path[0] == 0) {
        MessageBoxW(GetActiveWindow(), L"Choose a firmware image first.", APP_TITLE, MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (partition[0] == 0) {
        MessageBoxW(GetActiveWindow(), L"Type a partition name, for example: boot.", APP_TITLE, MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (!has_fastboot()) {
        log_line(L"fastboot.exe was not found in PATH.");
        log_line(L"Install Android platform-tools, then open this program again.");
        MessageBoxW(GetActiveWindow(), L"fastboot.exe was not found in PATH.\nInstall Android platform-tools and try again.", APP_TITLE, MB_OK | MB_ICONWARNING);
        return;
    }

    wchar_t cmd[2048];
    _snwprintf(cmd, 2048, L"fastboot flash %ls \"%ls\" 2>&1", partition, g_image_path);
    log_line(L"Running: fastboot flash");
    log_line(L"Keep the USB cable connected. Do not close the program.");
    int code = run_command(cmd, 1);
    if (code == 0) {
        log_line(L"Flash finished.");
        log_line(L"Run 'fastboot reboot' to restart the device.");
    } else {
        log_line(L"Flash failed. Check the partition name, the USB cable and the driver.");
    }
}

static void on_releases(void) {
    log_line(L"Opening releases page...");
    open_url(RELEASES_URL);
}

static HWND make_child(const wchar_t *cls, const wchar_t *text, DWORD style,
                       int x, int y, int w, int h, int id, HFONT font) {
    HWND c = CreateWindowExW(0, cls, text, WS_CHILD | WS_VISIBLE | style,
                             x, y, w, h, g_hwnd, (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    if (font) SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
    return c;
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        HINSTANCE inst = GetModuleHandleW(NULL);
        g_hwnd = hwnd;
        HFONT ui = CreateFontW(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET,
                               OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                               DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
        HFONT bold = CreateFontW(-24, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

        make_child(L"STATIC", L"FlashPak Mod Manager", 0, 20, 14, 420, 34, 0, bold);
        make_child(L"STATIC", L"Version 1.0  -  Windows only", 0, 20, 48, 420, 20, 0, ui);

        make_child(L"STATIC", L"Device:", 0, 20, 82, 100, 20, 0, ui);
        g_device = make_child(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL, 20, 102, 360, 120, ID_DEVICE_COMBO, ui);
        for (int i = 0; i < DEVICE_COUNT; i++) {
            SendMessageW(g_device, CB_ADDSTRING, 0, (LPARAM)DEVICE_NAMES[i]);
        }
        SendMessageW(g_device, CB_SETCURSEL, 0, 0);

        make_child(L"BUTTON", L"Download firmware (.img)", BS_PUSHBUTTON, 20, 138, 220, 30, ID_BTN_DOWNLOAD, ui);
        make_child(L"BUTTON", L"Releases page", BS_PUSHBUTTON, 250, 138, 130, 30, ID_BTN_RELEASES, ui);

        make_child(L"STATIC", L"Firmware image:", 0, 20, 182, 100, 20, 0, ui);
        make_child(L"BUTTON", L"Choose .img file...", BS_PUSHBUTTON, 20, 202, 150, 30, ID_BTN_CHOOSE, ui);
        g_file_label = make_child(L"STATIC", L"No image selected", 0, 180, 208, 280, 20, ID_FILE_LABEL, ui);

        make_child(L"STATIC", L"Partition:", 0, 400, 82, 100, 20, 0, ui);
        g_partition = make_child(L"EDIT", L"boot", WS_BORDER | ES_AUTOHSCROLL, 400, 102, 160, 24, ID_PARTITION_EDIT, ui);

        make_child(L"BUTTON", L"Flash image", BS_PUSHBUTTON, 400, 138, 160, 30, ID_BTN_FLASH, ui);

        g_log = make_child(L"EDIT", L"", WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL,
                           20, 250, 540, 150, ID_LOG_EDIT, ui);
        log_line(L"FlashPak Mod Manager 1.0");
        log_line(L"1. Download the firmware for your device.");
        log_line(L"2. Choose the .img file.");
        log_line(L"3. Connect the phone in fastboot mode and click Flash image.");
        (void)inst;
        return 0;
    }
    case WM_COMMAND:
        switch (LOWORD(wp)) {
        case ID_BTN_DOWNLOAD: on_download(); return 0;
        case ID_BTN_CHOOSE: on_choose(); return 0;
        case ID_BTN_FLASH: on_flash(); return 0;
        case ID_BTN_RELEASES: on_releases(); return 0;
        }
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE inst, HINSTANCE prev, LPSTR cmd, int show) {
    (void)prev; (void)cmd;
    InitCommonControls();
    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.hIcon = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hIconSm = LoadIconW(inst, MAKEINTRESOURCEW(1));
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"FlashPakModManager";
    if (!RegisterClassExW(&wc)) return 1;

    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, APP_TITLE,
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                                CW_USEDEFAULT, CW_USEDEFAULT, 600, 460,
                                NULL, NULL, inst, NULL);
    if (!hwnd) return 1;
    ShowWindow(hwnd, show);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
