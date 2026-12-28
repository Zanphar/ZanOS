// zanos-zubi.cpp
// ZanOS inside Windows (Zubi): installer and uninstaller in C++.
//
// One source builds one self-contained Windows program. It is the installer
// and the uninstaller. Use --uninstall (or the name Uninstall-ZanOS.exe) for
// uninstall mode.
//
// It uses only the Windows API and the C++ standard library. It has no
// script runtime and no extra DLLs. The program reads the ISO image directly
// (ISO 9660 with Joliet, including files larger than 4 GB), changes the boot
// entries with the Windows bcdedit.exe tool, and uses the Windows registry.

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0602
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#include <windows.h>
#include <wincrypt.h>
#include <winioctl.h>
#include <shellapi.h>
#include <commctrl.h>
#include <commdlg.h>

#include <string>
#include <vector>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <fstream>
#include <iostream>
#include <sstream>

#include <cwchar>

// ------------------------------------------------------------
//  Errors and small text helpers
// ------------------------------------------------------------
struct ZubiError {
    std::wstring msg;
};

// ------------------------------------------------------------
//  GUI state
// ------------------------------------------------------------
static HINSTANCE g_hInstance = nullptr;
static HICON g_appIcon = nullptr;
static HICON g_appIconSmall = nullptr;
static HWND g_hwndMain = nullptr;
static DWORD g_uiThreadId = 0;
static HWND g_hwndLog = nullptr;
static bool g_workerRunning = false;
static bool g_isUninstall = false;
static bool g_isResize = false;
static std::wstring g_resizeInstallDir;
static long long g_resizeCurrent = 0;
static HWND g_resizeEd = nullptr;
static HFONT g_resizeFont = nullptr;
static HFONT g_resizeTitleFont = nullptr;
static HANDLE g_logHandle = INVALID_HANDLE_VALUE;
static std::wstring g_logPath;

#define WM_ZUBI_DONE (WM_APP + 1)
#define WM_ZUBI_PROGRESS (WM_APP + 2)
#define WM_ZUBI_LOG (WM_APP + 3)

[[noreturn]] static void Fail(const std::wstring& msg)
{
    throw ZubiError{ msg };
}

static std::wstring Win32Err(DWORD e)
{
    if (e == 0) return L"no error";
    wchar_t* buf = nullptr;
    DWORD n = FormatMessageW(FORMAT_MESSAGE_ALLOCATE_BUFFER | FORMAT_MESSAGE_FROM_SYSTEM |
                                 FORMAT_MESSAGE_IGNORE_INSERTS,
                             nullptr, e, 0, (LPWSTR)&buf, 0, nullptr);
    std::wstring s = (n && buf) ? std::wstring(buf, n) : (L"error " + std::to_wstring(e));
    if (buf) LocalFree(buf);
    while (!s.empty() && (s.back() == L'\r' || s.back() == L'\n' || s.back() == L' ')) s.pop_back();
    return s + L" (error " + std::to_wstring(e) + L")";
}

static std::wstring LastErr()
{
    return Win32Err(GetLastError());
}

static std::wstring Lower(std::wstring s)
{
    for (auto& c : s) {
        if (c >= L'A' && c <= L'Z') c = (wchar_t)(c - L'A' + L'a');
    }
    return s;
}

static std::wstring Trim(const std::wstring& s)
{
    size_t a = 0, b = s.size();
    while (a < b && (s[a] == L' ' || s[a] == L'\t' || s[a] == L'\r' || s[a] == L'\n')) ++a;
    while (b > a && (s[b - 1] == L' ' || s[b - 1] == L'\t' || s[b - 1] == L'\r' || s[b - 1] == L'\n')) --b;
    return s.substr(a, b - a);
}

static std::wstring TrimLeftChars(const std::wstring& s, const std::wstring& chars)
{
    size_t a = 0;
    while (a < s.size() && chars.find(s[a]) != std::wstring::npos) ++a;
    return s.substr(a);
}

static bool IEquals(const std::wstring& a, const std::wstring& b)
{
    return Lower(a) == Lower(b);
}

static bool StartsWithI(const std::wstring& s, const std::wstring& prefix)
{
    return s.size() >= prefix.size() && Lower(s.substr(0, prefix.size())) == Lower(prefix);
}

static std::wstring JoinPath(const std::wstring& a, const std::wstring& b)
{
    if (a.empty()) return b;
    if (b.empty()) return a;
    if (a.back() == L'\\' || a.back() == L'/') return a + b;
    return a + L"\\" + b;
}

// Quote one argument for a Windows command line (CommandLineToArgvW rules).
static std::wstring QuoteWinArg(const std::wstring& s)
{
    if (!s.empty() && s.find_first_of(L" \t\"") == std::wstring::npos) return s;
    std::wstring out = L"\"";
    size_t backslashes = 0;
    for (wchar_t c : s) {
        if (c == L'\\') {
            ++backslashes;
        } else if (c == L'"') {
            out.append(backslashes * 2 + 1, L'\\');
            out.push_back(L'"');
            backslashes = 0;
        } else {
            out.append(backslashes, L'\\');
            out.push_back(c);
            backslashes = 0;
        }
    }
    out.append(backslashes * 2, L'\\');
    out.push_back(L'"');
    return out;
}

// Always quote, like the old PowerShell Quote-Arg helper.
static std::wstring QuoteArg(const std::wstring& s)
{
    std::wstring out = L"\"";
    for (wchar_t c : s) {
        if (c == L'"') out.push_back(L'\\');
        out.push_back(c);
    }
    out.push_back(L'"');
    return out;
}

// ------------------------------------------------------------
//  Console input and output
// ------------------------------------------------------------
static std::string WideToUtf8(const std::wstring& s)
{
    if (s.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0, nullptr, nullptr);
    if (n <= 0) return {};
    std::string out((size_t)n, '\0');
    WideCharToMultiByte(CP_UTF8, 0, s.data(), (int)s.size(), out.data(), n, nullptr, nullptr);
    return out;
}

static std::wstring BytesToWide(const std::string& b)
{
    if (b.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, b.data(), (int)b.size(), nullptr, 0);
    if (n <= 0) n = MultiByteToWideChar(CP_ACP, 0, b.data(), (int)b.size(), nullptr, 0);
    if (n <= 0) return {};
    std::wstring out((size_t)n, L'\0');
    UINT cp = CP_UTF8;
    if (MultiByteToWideChar(cp, 0, b.data(), (int)b.size(), out.data(), n) <= 0) {
        MultiByteToWideChar(CP_ACP, 0, b.data(), (int)b.size(), out.data(), n);
    }
    return out;
}

static void Out(const std::wstring& text)
{
    std::string b = WideToUtf8(text);
    if (!b.empty()) {
        HANDLE h = GetStdHandle(STD_OUTPUT_HANDLE);
        DWORD written = 0;
        WriteFile(h, b.data(), (DWORD)b.size(), &written, nullptr);
        if (g_logHandle != INVALID_HANDLE_VALUE) {
            DWORD logWritten = 0;
            WriteFile(g_logHandle, b.data(), (DWORD)b.size(), &logWritten, nullptr);
        }
    }
    if (!g_hwndLog || !g_hwndMain) return;
    if (GetCurrentThreadId() == g_uiThreadId) {
        int len = GetWindowTextLengthW(g_hwndLog);
        SendMessageW(g_hwndLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);
        SendMessageW(g_hwndLog, EM_REPLACESEL, FALSE, (LPARAM)text.c_str());
        SendMessageW(g_hwndLog, WM_VSCROLL, SB_BOTTOM, 0);
    } else {
        // Marshal the text to the UI thread instead of touching the control
        // from a worker thread.
        std::wstring* s = new std::wstring(text);
        if (!PostMessageW(g_hwndMain, WM_ZUBI_LOG, 0, (LPARAM)s)) {
            delete s;
        }
    }
}

static void OutLine(const std::wstring& text = L"")
{
    Out(text + L"\r\n");
}

// Read one line from a console. The GUI collects all input in wizard pages.
static std::wstring ReadLine(const std::wstring& prompt, bool hidden = false)
{
    Out(prompt);
    HANDLE hin = GetStdHandle(STD_INPUT_HANDLE);
    DWORD mode = 0;
    bool isConsole = GetConsoleMode(hin, &mode) != 0;
    std::wstring line;
    if (isConsole) {
        DWORD oldMode = mode;
        if (hidden) {
            SetConsoleMode(hin, (mode & ~ENABLE_ECHO_INPUT) | ENABLE_LINE_INPUT);
        }
        wchar_t buf[1024];
        for (;;) {
            DWORD n = 0;
            if (!ReadConsoleW(hin, buf, 1024, &n, nullptr) || n == 0) break;
            line.append(buf, n);
            if (line.find(L'\n') != std::wstring::npos) break;
            if (n < 1024) break;
        }
        if (hidden) {
            SetConsoleMode(hin, oldMode);
            OutLine();
        }
    } else {
        std::string bytes;
        char c = 0;
        DWORD n = 0;
        while (ReadFile(hin, &c, 1, &n, nullptr) && n == 1) {
            if (c == '\n') break;
            if (c != '\r') bytes.push_back(c);
        }
        line = BytesToWide(bytes);
    }
    while (!line.empty() && (line.back() == L'\n' || line.back() == L'\r')) line.pop_back();
    return line;
}

static void Wipe(std::wstring& s)
{
    if (!s.empty()) {
        SecureZeroMemory(&s[0], s.size() * sizeof(wchar_t));
        s.clear();
    }
}

// ------------------------------------------------------------
//  File system helpers
// ------------------------------------------------------------
static std::wstring FsPath(const std::wstring& p)
{
    if (p.rfind(L"\\\\?\\", 0) == 0) return p;
    if (p.size() >= 240 && ((p.size() >= 2 && p[1] == L':') || p.rfind(L"\\\\", 0) == 0)) {
        return L"\\\\?\\" + p;
    }
    return p;
}

static DWORD AttributesOf(const std::wstring& p)
{
    return GetFileAttributesW(FsPath(p).c_str());
}

static bool PathExists(const std::wstring& p)
{
    return AttributesOf(p) != INVALID_FILE_ATTRIBUTES;
}

static bool FileExists(const std::wstring& p)
{
    DWORD a = AttributesOf(p);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

static bool DirExists(const std::wstring& p)
{
    DWORD a = AttributesOf(p);
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY) != 0;
}

static uint64_t FileSizeOf(const std::wstring& p)
{
    WIN32_FILE_ATTRIBUTE_DATA d{};
    if (!GetFileAttributesExW(FsPath(p).c_str(), GetFileExInfoStandard, &d)) {
        Fail(L"Could not read the file " + p + L": " + LastErr());
    }
    return ((uint64_t)d.nFileSizeHigh << 32) | d.nFileSizeLow;
}

static std::wstring GetModulePath()
{
    std::vector<wchar_t> buf(32768);
    DWORD n = GetModuleFileNameW(nullptr, buf.data(), (DWORD)buf.size());
    if (n == 0 || n >= buf.size()) Fail(L"Could not read the program path: " + LastErr());
    return std::wstring(buf.data(), n);
}

static std::wstring GetExeDir()
{
    std::wstring p = GetModulePath();
    size_t i = p.find_last_of(L"\\/");
    return i == std::wstring::npos ? L"." : p.substr(0, i);
}

static void CenterWindowOnScreen(HWND hwnd)
{
    if (!hwnd) return;
    RECT rc{};
    if (!GetWindowRect(hwnd, &rc)) return;
    int w = rc.right - rc.left;
    int h = rc.bottom - rc.top;
    HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    int x = 0, y = 0;
    if (GetMonitorInfoW(mon, &mi)) {
        int sw = mi.rcWork.right - mi.rcWork.left;
        int sh = mi.rcWork.bottom - mi.rcWork.top;
        x = mi.rcWork.left + (sw - w) / 2;
        y = mi.rcWork.top + (sh - h) / 2;
    } else {
        int sw = GetSystemMetrics(SM_CXSCREEN);
        int sh = GetSystemMetrics(SM_CYSCREEN);
        x = (sw - w) / 2;
        y = (sh - h) / 2;
    }
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    SetWindowPos(hwnd, nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

static void FillSolidRect(HDC dc, RECT rc, COLORREF color)
{
    HBRUSH b = CreateSolidBrush(color);
    FillRect(dc, &rc, b);
    DeleteObject(b);
}

static void RegisterZubiWindowClass(WNDPROC proc, const wchar_t* className)
{
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = proc;
    wc.hInstance = g_hInstance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = g_appIcon;
    wc.hIconSm = g_appIconSmall ? g_appIconSmall : g_appIcon;
    wc.hbrBackground = (HBRUSH)GetStockObject(WHITE_BRUSH);
    wc.lpszClassName = className;
    RegisterClassExW(&wc);
}

static std::wstring FullPath(const std::wstring& p)
{
    DWORD n = GetFullPathNameW(p.c_str(), 0, nullptr, nullptr);
    if (n == 0) return p;
    std::vector<wchar_t> buf(n + 2, L'\0');
    DWORD m = GetFullPathNameW(p.c_str(), (DWORD)buf.size(), buf.data(), nullptr);
    if (m == 0 || m >= buf.size()) return p;
    return std::wstring(buf.data(), m);
}

static std::wstring CurrentDir()
{
    DWORD n = GetCurrentDirectoryW(0, nullptr);
    if (n == 0) return L".";
    std::vector<wchar_t> buf(n + 2, L'\0');
    DWORD m = GetCurrentDirectoryW((DWORD)buf.size(), buf.data());
    if (m == 0 || m >= buf.size()) return L".";
    return std::wstring(buf.data(), m);
}

static bool PathIsInside(const std::wstring& child, const std::wstring& parent)
{
    std::wstring c = Lower(FullPath(child));
    std::wstring p = Lower(FullPath(parent));
    while (!p.empty() && (p.back() == L'\\' || p.back() == L'/')) p.pop_back();
    if (p.empty()) return false;
    if (c == p) return true;
    return c.size() > p.size() && c.compare(0, p.size(), p) == 0 && (c[p.size()] == L'\\' || c[p.size()] == L'/');
}

static void MakeDirs(const std::wstring& path)
{
    std::wstring p = path;
    std::replace(p.begin(), p.end(), L'/', L'\\');
    if (p.empty()) return;
    for (size_t i = 0; i <= p.size(); ++i) {
        if (i == p.size() || p[i] == L'\\') {
            std::wstring part = p.substr(0, i);
            if (!part.empty() && !(part.size() == 2 && part[1] == L':')) {
                if (!CreateDirectoryW(FsPath(part).c_str(), nullptr)) {
                    DWORD e = GetLastError();
                    if (e != ERROR_ALREADY_EXISTS) {
                        Fail(L"Could not make the folder " + part + L": " + Win32Err(e));
                    }
                    DWORD a = GetFileAttributesW(FsPath(part).c_str());
                    if (a == INVALID_FILE_ATTRIBUTES || !(a & FILE_ATTRIBUTE_DIRECTORY)) {
                        Fail(L"Could not make the folder " + part + L": a file with that name exists.");
                    }
                }
            }
            while (i + 1 < p.size() && p[i + 1] == L'\\') ++i;
        }
    }
}

static void CopyOneFile(const std::wstring& src, const std::wstring& dst)
{
    std::wstring a = FsPath(src);
    std::wstring b = FsPath(dst);
    DWORD attr = GetFileAttributesW(b.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_READONLY)) {
        SetFileAttributesW(b.c_str(), attr & ~FILE_ATTRIBUTE_READONLY);
    }
    if (!CopyFileW(a.c_str(), b.c_str(), FALSE)) {
        Fail(L"Could not copy " + src + L" to " + dst + L": " + LastErr());
    }
}

static bool DeleteTreeImpl(const std::wstring& path, std::wstring& err)
{
    std::wstring full = FsPath(path);
    DWORD attr = GetFileAttributesW(full.c_str());
    if (attr == INVALID_FILE_ATTRIBUTES) {
        DWORD e = GetLastError();
        if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) return true;
        attr = 0;
    }
    if (!(attr & FILE_ATTRIBUTE_DIRECTORY)) {
        // Old installs may leave read-only, hidden or system files behind.
        DWORD keep = attr & (FILE_ATTRIBUTE_ARCHIVE | FILE_ATTRIBUTE_NOT_CONTENT_INDEXED |
                             FILE_ATTRIBUTE_TEMPORARY | FILE_ATTRIBUTE_OFFLINE);
        if ((attr & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0) {
            SetFileAttributesW(full.c_str(), keep);
        }
        for (int tryNo = 0; tryNo < 3; ++tryNo) {
            if (DeleteFileW(full.c_str())) return true;
            DWORD e = GetLastError();
            if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) return true;
            if (tryNo < 2) {
                SetFileAttributesW(full.c_str(), keep);
                Sleep(200);
            } else {
                err = Win32Err(e);
                return false;
            }
        }
        return true;
    }
    // A junction or other reparse point: remove the link, do not go inside it.
    if ((attr & FILE_ATTRIBUTE_REPARSE_POINT) != 0) {
        if (!RemoveDirectoryW(full.c_str())) {
            DWORD e = GetLastError();
            if (e != ERROR_FILE_NOT_FOUND && e != ERROR_PATH_NOT_FOUND) {
                err = Win32Err(e);
                return false;
            }
        }
        return true;
    }
    std::wstring pat = full;
    if (!pat.empty() && pat.back() != L'\\') pat += L"\\";
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((pat + L"*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
            std::wstring child = path + L"\\" + fd.cFileName;
            if (!DeleteTreeImpl(child, err)) {
                FindClose(h);
                return false;
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    } else {
        DWORD e = GetLastError();
        if (e != ERROR_FILE_NOT_FOUND && e != ERROR_PATH_NOT_FOUND) {
            err = Win32Err(e);
            return false;
        }
    }
    for (int tryNo = 0; tryNo < 3; ++tryNo) {
        if (RemoveDirectoryW(full.c_str())) return true;
        DWORD e = GetLastError();
        if (e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND) return true;
        if (tryNo < 2) {
            DWORD now = GetFileAttributesW(full.c_str());
            if (now != INVALID_FILE_ATTRIBUTES) {
                SetFileAttributesW(full.c_str(), now & ~(FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN |
                                                         FILE_ATTRIBUTE_SYSTEM));
            }
            Sleep(200);
        } else {
            err = Win32Err(e);
            return false;
        }
    }
    return true;
}

static void DeleteTree(const std::wstring& path)
{
    std::wstring err;
    if (!DeleteTreeImpl(path, err)) {
        Fail(L"Could not remove " + path + L": " + err);
    }
}

static void TryDeleteTree(const std::wstring& path)
{
    std::wstring err;
    DeleteTreeImpl(path, err);
}

static void WriteTextUtf8(const std::wstring& path, const std::wstring& text)
{
    std::string b = WideToUtf8(text);
    HANDLE h = CreateFileW(FsPath(path).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                           FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        Fail(L"Could not write " + path + L": " + LastErr());
    }
    DWORD written = 0;
    const char* p = b.data();
    size_t left = b.size();
    bool ok = true;
    while (left > 0) {
        DWORD chunk = (DWORD)std::min<size_t>(left, 1u << 20);
        if (!WriteFile(h, p, chunk, &written, nullptr) || written != chunk) {
            ok = false;
            break;
        }
        p += chunk;
        left -= chunk;
    }
    DWORD e = GetLastError();
    CloseHandle(h);
    if (!ok) Fail(L"Could not write " + path + L": " + Win32Err(e));
}

// Read a whole text file as UTF-8 (up to 16 MB). Fail on error.
static std::wstring ReadTextUtf8(const std::wstring& path)
{
    HANDLE h = CreateFileW(FsPath(path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        Fail(L"Could not read " + path + L": " + LastErr());
    }
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart < 0 || sz.QuadPart > (16 << 20)) {
        CloseHandle(h);
        Fail(L"Could not read " + path + L": the file is too large.");
    }
    std::string bytes((size_t)sz.QuadPart, '\0');
    size_t got = 0;
    while (got < bytes.size()) {
        DWORD n = 0;
        DWORD want = (DWORD)std::min<size_t>(bytes.size() - got, (size_t)1 << 20);
        if (!ReadFile(h, &bytes[got], want, &n, nullptr) || n == 0) break;
        got += n;
    }
    DWORD e = GetLastError();
    CloseHandle(h);
    if (got != bytes.size()) {
        Fail(L"Could not read " + path + L": " + Win32Err(e));
    }
    if (bytes.size() >= 3 && (unsigned char)bytes[0] == 0xEF &&
        (unsigned char)bytes[1] == 0xBB && (unsigned char)bytes[2] == 0xBF) {
        bytes.erase(0, 3);
    }
    return BytesToWide(bytes);
}

// ------------------------------------------------------------
//  Registry helpers
// ------------------------------------------------------------
static bool RegGetString(HKEY root, const wchar_t* sub, const wchar_t* name, std::wstring& out)
{
    HKEY k = nullptr;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS) return false;
    DWORD type = 0, cb = 0;
    LONG r = RegQueryValueExW(k, name, nullptr, &type, nullptr, &cb);
    bool ok = false;
    if (r == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && cb > 0) {
        std::vector<wchar_t> buf(cb / sizeof(wchar_t) + 2, L'\0');
        r = RegQueryValueExW(k, name, nullptr, &type, (LPBYTE)buf.data(), &cb);
        if (r == ERROR_SUCCESS) {
            out = buf.data();
            ok = true;
        }
    }
    RegCloseKey(k);
    return ok;
}

static bool RegGetDword(HKEY root, const wchar_t* sub, const wchar_t* name, DWORD& out)
{
    HKEY k = nullptr;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS) return false;
    DWORD type = 0, cb = 0;
    LONG r = RegQueryValueExW(k, name, nullptr, &type, nullptr, &cb);
    bool ok = false;
    if (r == ERROR_SUCCESS && type == REG_DWORD && cb == sizeof(DWORD)) {
        DWORD v = 0;
        r = RegQueryValueExW(k, name, nullptr, &type, (LPBYTE)&v, &cb);
        if (r == ERROR_SUCCESS) {
            out = v;
            ok = true;
        }
    } else if (r == ERROR_SUCCESS && (type == REG_SZ || type == REG_EXPAND_SZ) && cb > 0) {
        std::vector<wchar_t> buf(cb / sizeof(wchar_t) + 2, L'\0');
        r = RegQueryValueExW(k, name, nullptr, &type, (LPBYTE)buf.data(), &cb);
        if (r == ERROR_SUCCESS) {
            try {
                out = (DWORD)std::stoul(std::wstring(buf.data()));
                ok = true;
            } catch (...) {
            }
        }
    }
    RegCloseKey(k);
    return ok;
}

static void RegSetString(HKEY root, const wchar_t* sub, const wchar_t* name, const std::wstring& value)
{
    HKEY k = nullptr;
    LONG r = RegCreateKeyExW(root, sub, 0, nullptr, REG_OPTION_NON_VOLATILE,
                             KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &k, nullptr);
    if (r != ERROR_SUCCESS) Fail(L"Could not open the registry key " + std::wstring(sub) + L": " + Win32Err((DWORD)r));
    r = RegSetValueExW(k, name, 0, REG_SZ, (const BYTE*)value.c_str(),
                       (DWORD)((value.size() + 1) * sizeof(wchar_t)));
    RegCloseKey(k);
    if (r != ERROR_SUCCESS) Fail(L"Could not write the registry value " + std::wstring(name) + L": " + Win32Err((DWORD)r));
}

static void RegSetDword(HKEY root, const wchar_t* sub, const wchar_t* name, DWORD value)
{
    HKEY k = nullptr;
    LONG r = RegCreateKeyExW(root, sub, 0, nullptr, REG_OPTION_NON_VOLATILE,
                             KEY_SET_VALUE | KEY_WOW64_64KEY, nullptr, &k, nullptr);
    if (r != ERROR_SUCCESS) Fail(L"Could not open the registry key " + std::wstring(sub) + L": " + Win32Err((DWORD)r));
    r = RegSetValueExW(k, name, 0, REG_DWORD, (const BYTE*)&value, sizeof(value));
    RegCloseKey(k);
    if (r != ERROR_SUCCESS) Fail(L"Could not write the registry value " + std::wstring(name) + L": " + Win32Err((DWORD)r));
}

static void RegDeleteTreeIfExists(HKEY root, const wchar_t* sub)
{
    RegDeleteTreeW(root, sub);
}

static bool RegKeyExists(HKEY root, const wchar_t* sub)
{
    HKEY k = nullptr;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS) return false;
    RegCloseKey(k);
    return true;
}

static void RegDeleteKeyIfEmpty(HKEY root, const wchar_t* sub)
{
    HKEY k = nullptr;
    if (RegOpenKeyExW(root, sub, 0, KEY_READ | KEY_WOW64_64KEY, &k) != ERROR_SUCCESS) return;
    DWORD nsub = 0, nval = 0, cmax = 0, vmax = 0;
    RegQueryInfoKeyW(k, nullptr, nullptr, nullptr, &nsub, &cmax, nullptr, &nval, &vmax, nullptr, nullptr, nullptr);
    RegCloseKey(k);
    if (nsub == 0 && nval == 0) RegDeleteKeyExW(root, sub, KEY_WOW64_64KEY, 0);
}

// ------------------------------------------------------------
//  Process capture (bcdedit.exe)
// ------------------------------------------------------------
struct ProcResult {
    DWORD exitCode = 1;
    std::wstring output;
};

static std::wstring SystemExe(const wchar_t* name)
{
    std::vector<wchar_t> buf(32768);
    UINT n = GetSystemDirectoryW(buf.data(), (DWORD)buf.size());
    if (n == 0 || n >= buf.size()) return name;
    return JoinPath(std::wstring(buf.data(), n), name);
}

static ProcResult RunCapture(const std::wstring& exe, const std::wstring& args)
{
    ProcResult res;
    SECURITY_ATTRIBUTES sa{};
    sa.nLength = sizeof(sa);
    sa.bInheritHandle = TRUE;
    HANDLE rd = nullptr, wr = nullptr;
    if (!CreatePipe(&rd, &wr, &sa, 0)) {
        Fail(L"Could not run " + exe + L": " + LastErr());
    }
    SetHandleInformation(rd, HANDLE_FLAG_INHERIT, 0);

    STARTUPINFOW si{};
    si.cb = sizeof(si);
    si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
    si.wShowWindow = SW_HIDE;
    si.hStdOutput = wr;
    si.hStdError = wr;
    si.hStdInput = GetStdHandle(STD_INPUT_HANDLE);

    std::wstring cmd = QuoteWinArg(exe);
    if (!args.empty()) cmd += L" " + args;
    std::vector<wchar_t> cmdBuf(cmd.begin(), cmd.end());
    cmdBuf.push_back(L'\0');

    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(exe.c_str(), cmdBuf.data(), nullptr, nullptr, TRUE, CREATE_NO_WINDOW,
                        nullptr, nullptr, &si, &pi)) {
        DWORD e = GetLastError();
        CloseHandle(wr);
        CloseHandle(rd);
        Fail(L"Could not run " + exe + L": " + Win32Err(e));
    }
    CloseHandle(wr);
    std::string bytes;
    char buf[4096];
    DWORD n = 0;
    while (ReadFile(rd, buf, sizeof(buf), &n, nullptr) && n > 0) {
        bytes.append(buf, n);
    }
    CloseHandle(rd);
    WaitForSingleObject(pi.hProcess, INFINITE);
    DWORD code = 1;
    GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    res.exitCode = code;
    res.output = BytesToWide(bytes);
    return res;
}

static std::wstring BcdExe()
{
    return SystemExe(L"bcdedit.exe");
}

static std::wstring JoinArgs(const std::vector<std::wstring>& args)
{
    std::wstring s;
    for (const auto& a : args) {
        if (!s.empty()) s += L" ";
        s += QuoteWinArg(a);
    }
    return s;
}

static std::wstring ParseBcdGuid(const std::wstring& text)
{
    for (size_t i = 0; i + 38 <= text.size(); ++i) {
        if (text[i] != L'{') continue;
        bool ok = true;
        for (size_t j = 0; j < 38 && ok; ++j) {
            wchar_t c = text[i + j];
            if (j == 0) ok = (c == L'{');
            else if (j == 37) ok = (c == L'}');
            else if (j == 9 || j == 14 || j == 19 || j == 24) ok = (c == L'-');
            else ok = ((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f') || (c >= L'A' && c <= L'F'));
        }
        if (ok) return text.substr(i, 38);
    }
    return L"";
}

static std::wstring RunBcd(const std::vector<std::wstring>& args)
{
    std::wstring line = JoinArgs(args);
    ProcResult r = RunCapture(BcdExe(), line);
    if (r.exitCode != 0) {
        Fail(L"bcdedit failed: bcdedit " + line + L"\n" + Trim(r.output));
    }
    return r.output;
}

// ------------------------------------------------------------
//  ISO 9660 reader (Joliet, multi-extent files)
// ------------------------------------------------------------
static uint32_t Le32(const unsigned char* p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static uint16_t Le16(const unsigned char* p)
{
    return (uint16_t)p[0] | ((uint16_t)p[1] << 8);
}

struct IsoExtent {
    uint64_t lba = 0;
    uint64_t size = 0;
};

struct IsoEntry {
    std::wstring name;
    bool isDir = false;
    std::vector<IsoExtent> extents;
    uint64_t totalSize() const
    {
        uint64_t t = 0;
        for (const auto& e : extents) t += e.size;
        return t;
    }
};

struct IsoDirRecord {
    uint32_t lba = 0;
    uint32_t size = 0;
};

class IsoImage {
public:
    ~IsoImage() { Close(); }

    void Open(const std::wstring& path)
    {
        Close();
        h = CreateFileW(FsPath(path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                        nullptr, OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            Fail(L"Could not open the ZanOS ISO file: " + path + L": " + LastErr());
        }
        unsigned char sec[2048];
        bool havePrimary = false, haveJoliet = false;
        int jolietLevel = 0;
        IsoDirRecord primaryRoot{}, jolietRoot{};
        for (uint32_t s = 16; s < 64; ++s) {
            if (!ReadRaw((uint64_t)s * 2048, sec, 2048)) {
                Fail(L"Could not read the ZanOS ISO file: " + path);
            }
            unsigned char type = sec[0];
            if (type == 0) break;
            if (type == 1 || (type == 2 && sec[88] == '%' && sec[89] == '/')) {
                uint32_t bs = Le16(sec + 128);
                if (bs != 2048) continue;
                IsoDirRecord root{};
                root.lba = Le32(sec + 156 + 2);
                root.size = Le32(sec + 156 + 10);
                if (type == 1 && !havePrimary) {
                    primaryRoot = root;
                    havePrimary = true;
                } else if (type == 2) {
                    int level = sec[90];
                    if (!haveJoliet || level > jolietLevel) {
                        jolietRoot = root;
                        haveJoliet = true;
                        jolietLevel = level;
                    }
                }
            }
        }
        if (!havePrimary && !haveJoliet) {
            Fail(L"The ZanOS ISO file cannot be read as an ISO 9660 image.");
        }
        if (haveJoliet) {
            isJoliet = true;
            root = jolietRoot;
        } else {
            isJoliet = false;
            root = primaryRoot;
        }
    }

    void Close()
    {
        if (h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
            h = INVALID_HANDLE_VALUE;
        }
        pos = UINT64_MAX;
    }

    bool Find(const std::vector<std::wstring>& parts, IsoEntry& out)
    {
        if (h == INVALID_HANDLE_VALUE) return false;
        IsoEntry cur;
        cur.name = L"/";
        cur.isDir = true;
        cur.extents.push_back(IsoExtent{ root.lba, root.size });
        for (const auto& part : parts) {
            if (!cur.isDir) return false;
            std::vector<IsoEntry> list;
            if (!ReadDir(cur, list)) return false;
            bool found = false;
            for (const auto& e : list) {
                if (IEquals(e.name, part)) {
                    cur = e;
                    found = true;
                    break;
                }
            }
            if (!found) return false;
        }
        out = cur;
        return true;
    }

    // List the entries of a directory. Returns false if the path is missing.
    bool ListDir(const std::vector<std::wstring>& parts, std::vector<IsoEntry>& out)
    {
        if (h == INVALID_HANDLE_VALUE) return false;
        IsoEntry cur;
        cur.name = L"/";
        cur.isDir = true;
        cur.extents.push_back(IsoExtent{ root.lba, root.size });
        for (const auto& part : parts) {
            if (!cur.isDir) return false;
            std::vector<IsoEntry> list;
            if (!ReadDir(cur, list)) return false;
            bool found = false;
            for (const auto& e : list) {
                if (IEquals(e.name, part)) {
                    cur = e;
                    found = true;
                    break;
                }
            }
            if (!found) return false;
        }
        if (!cur.isDir) return false;
        return ReadDir(cur, out);
    }

    void CopyTo(const IsoEntry& entry, const std::wstring& dst,
                const std::function<void(uint64_t, uint64_t)>& progress)
    {
        if (entry.isDir) Fail(L"Cannot copy the folder " + entry.name);
        HANDLE out = CreateFileW(FsPath(dst).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                                 FILE_ATTRIBUTE_NORMAL, nullptr);
        if (out == INVALID_HANDLE_VALUE) {
            Fail(L"Could not write " + dst + L": " + LastErr());
        }
        uint64_t total = entry.totalSize();
        uint64_t done = 0;
        std::vector<unsigned char> buf(1 << 20);
        DWORD werr = 0;
        bool ok = true;
        for (const auto& ex : entry.extents) {
            uint64_t left = ex.size;
            uint64_t off = ex.lba * 2048ULL;
            while (left > 0) {
                DWORD want = (DWORD)std::min<uint64_t>(left, buf.size());
                if (!ReadAt(off, buf.data(), want)) {
                    werr = GetLastError();
                    ok = false;
                    break;
                }
                DWORD written = 0;
                if (!WriteFile(out, buf.data(), want, &written, nullptr) || written != want) {
                    werr = GetLastError();
                    ok = false;
                    break;
                }
                off += want;
                left -= want;
                done += want;
                if (progress) progress(done, total);
            }
            if (!ok) break;
        }
        CloseHandle(out);
        if (!ok) {
            DeleteFileW(FsPath(dst).c_str());
            Fail(L"Could not copy " + entry.name + L" from the ISO to " + dst + L": " + Win32Err(werr));
        }
    }

private:
    HANDLE h = INVALID_HANDLE_VALUE;
    bool isJoliet = false;
    IsoDirRecord root{};
    uint64_t pos = UINT64_MAX;

    bool ReadRaw(uint64_t off, void* buf, DWORD len)
    {
        if (h == INVALID_HANDLE_VALUE) return false;
        if (pos != off) {
            LARGE_INTEGER li{};
            li.QuadPart = (LONGLONG)off;
            if (!SetFilePointerEx(h, li, nullptr, FILE_BEGIN)) return false;
            pos = off;
        }
        unsigned char* p = (unsigned char*)buf;
        DWORD left = len;
        while (left > 0) {
            DWORD n = 0;
            if (!ReadFile(h, p, left, &n, nullptr) || n == 0) return false;
            p += n;
            left -= n;
            pos += n;
        }
        return true;
    }

    bool ReadAt(uint64_t off, void* buf, DWORD len) { return ReadRaw(off, buf, len); }

    bool ReadExtentList(const std::vector<IsoExtent>& extents, std::vector<unsigned char>& out)
    {
        uint64_t total = 0;
        for (const auto& e : extents) {
            if (e.size > (1ULL << 30)) return false;
            total += e.size;
        }
        if (total > (1ULL << 30)) return false;
        out.clear();
        out.reserve((size_t)total);
        std::vector<unsigned char> chunk(64 * 1024);
        for (const auto& e : extents) {
            uint64_t left = e.size;
            uint64_t off = e.lba * 2048ULL;
            while (left > 0) {
                DWORD want = (DWORD)std::min<uint64_t>(left, chunk.size());
                if (!ReadAt(off, chunk.data(), want)) return false;
                out.insert(out.end(), chunk.begin(), chunk.begin() + want);
                off += want;
                left -= want;
            }
        }
        return true;
    }

    // Read the Rock Ridge (SUSP) name entries from a System Use area.
    // Returns true if an NM entry gave a name (with possible CE continuation).
    bool ParseSuspName(const unsigned char* su, size_t n, std::wstring& name, bool& hasName, int depth)
    {
        size_t q = 0;
        while (q + 4 <= n) {
            const unsigned char* e = su + q;
            size_t elen = e[2];
            if (elen < 4 || q + elen > n) break;
            if (e[0] == 'S' && e[1] == 'T') break;
            if (e[0] == 'N' && e[1] == 'M' && elen >= 5) {
                unsigned char flags = e[4];
                if (flags & 0x02) {
                    // CURRENT: "."
                } else if (flags & 0x04) {
                    // PARENT: ".."
                } else {
                    for (size_t i = 5; i < elen; ++i) name.push_back((wchar_t)e[i]);
                    hasName = true;
                }
            } else if (e[0] == 'C' && e[1] == 'E' && elen >= 28 && depth < 4) {
                uint32_t block = Le32(e + 4);
                uint32_t offset = Le32(e + 8);
                uint32_t length = Le32(e + 12);
                if (length > 0 && length <= 65536) {
                    std::vector<unsigned char> cont(length);
                    if (ReadAt((uint64_t)block * 2048ULL + offset, cont.data(), length)) {
                        ParseSuspName(cont.data(), cont.size(), name, hasName, depth + 1);
                    }
                }
            }
            q += elen;
        }
        return hasName;
    }

    bool ReadDir(const IsoEntry& dir, std::vector<IsoEntry>& out)
    {
        std::vector<unsigned char> data;
        if (!ReadExtentList(dir.extents, data)) return false;
        out.clear();
        size_t p = 0;
        bool inMulti = false;
        IsoEntry cur;
        while (p < data.size()) {
            unsigned char len = data[p];
            if (len == 0) {
                size_t next = (p / 2048 + 1) * 2048;
                if (next <= p) break;
                p = next;
                continue;
            }
            if (p + len > data.size() || len < 34) break;
            const unsigned char* r = &data[p];
            uint32_t lba = Le32(r + 2);
            uint32_t dlen = Le32(r + 10);
            unsigned char flags = r[25];
            unsigned char nameLen = r[32];
            bool multi = (flags & 0x80) != 0;
            bool isDir = (flags & 0x02) != 0;
            if (33u + nameLen > len) {
                p += len;
                continue;
            }
            std::wstring name;
            if (nameLen == 1 && r[33] == 0) {
                name = L".";
            } else if (nameLen == 1 && r[33] == 1) {
                name = L"..";
            } else {
                // Prefer the Rock Ridge name when the image has it.
                size_t suOff = 33u + (size_t)nameLen + ((nameLen % 2 == 0) ? 1u : 0u);
                bool rrHas = false;
                std::wstring rrName;
                if (suOff < len) {
                    ParseSuspName(r + suOff, len - suOff, rrName, rrHas, 0);
                }
                if (rrHas && !rrName.empty()) {
                    name = rrName;
                } else if (isJoliet) {
                    for (unsigned i = 0; i + 1 < nameLen; i += 2) {
                        wchar_t c = (wchar_t)(((wchar_t)r[33 + i] << 8) | r[33 + i + 1]);
                        name.push_back(c);
                    }
                } else {
                    for (unsigned i = 0; i < nameLen; ++i) name.push_back((wchar_t)r[33 + i]);
                    size_t semi = name.find(L';');
                    if (semi != std::wstring::npos) name = name.substr(0, semi);
                }
            }
            if (inMulti) {
                cur.extents.push_back(IsoExtent{ lba, dlen });
                if (!multi) {
                    out.push_back(cur);
                    inMulti = false;
                    cur = IsoEntry{};
                }
            } else if (name == L"." || name == L"..") {
                // skipped
            } else {
                IsoEntry e;
                e.name = name;
                e.isDir = isDir;
                e.extents.push_back(IsoExtent{ lba, dlen });
                if (multi) {
                    cur = e;
                    inMulti = true;
                } else {
                    out.push_back(e);
                }
            }
            p += len;
        }
        if (inMulti) out.push_back(cur);
        return true;
    }
};

// ------------------------------------------------------------
//  System helpers: elevation, firmware, Secure Boot, size, ESP
// ------------------------------------------------------------
static bool IsAdmin()
{
    HANDLE tok = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) return false;
    TOKEN_ELEVATION elev{};
    DWORD cb = sizeof(elev);
    bool ok = GetTokenInformation(tok, TokenElevation, &elev, cb, &cb) && elev.TokenIsElevated;
    CloseHandle(tok);
    return ok;
}

static void Elevate(int argc, wchar_t** argv)
{
    std::wstring exe = GetModulePath();
    std::wstring args;
    for (int i = 1; i < argc; ++i) {
        if (!args.empty()) args += L" ";
        args += QuoteWinArg(argv[i]);
    }
    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"runas";
    sei.lpFile = exe.c_str();
    sei.lpParameters = args.empty() ? nullptr : args.c_str();
    sei.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&sei)) {
        OutLine(L"ZanOS needs administrator rights to change the boot entry.");
        OutLine(L"Right-click the file and pick \"Run as administrator\", or open an elevated Command Prompt.");
        ExitProcess(1);
    }
    if (sei.hProcess) CloseHandle(sei.hProcess);
}

static std::wstring GetFirmwareType()
{
    HKEY k = nullptr;
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control", 0,
                      KEY_READ | KEY_WOW64_64KEY, &k) == ERROR_SUCCESS) {
        DWORD v = 0, type = 0, cb = sizeof(v);
        LONG r = RegQueryValueExW(k, L"PEFirmwareType", nullptr, &type, (LPBYTE)&v, &cb);
        RegCloseKey(k);
        if (r == ERROR_SUCCESS && type == REG_DWORD) {
            if (v == 2) return L"UEFI";
            if (v == 1) return L"BIOS";
        }
    }
    wchar_t sysroot[MAX_PATH + 1];
    DWORD n = GetEnvironmentVariableW(L"SystemRoot", sysroot, MAX_PATH);
    if (n > 0 && n <= MAX_PATH) {
        if (FileExists(JoinPath(std::wstring(sysroot, n), L"Boot\\EFI\\bootmgfw.efi"))) return L"UEFI";
    }
    return L"BIOS";
}

static std::wstring GetSecureBootState()
{
    DWORD v = 0;
    if (RegGetDword(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\SecureBoot\\State",
                    L"UEFISecureBootEnabled", v)) {
        return v ? L"On" : L"Off";
    }
    // Fallback: read the SecureBoot EFI variable.
    typedef DWORD(WINAPI * GetFwVarFn)(LPCWSTR, LPCWSTR, LPVOID, DWORD);
    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    auto fn = k32 ? (GetFwVarFn)(void*)GetProcAddress(k32, "GetFirmwareEnvironmentVariableW") : nullptr;
    if (fn) {
        unsigned char val = 0;
        DWORD got = fn(L"SecureBoot", L"{8be4df61-93ca-11d2-aa0d-00e098032b8c}", &val, sizeof(val));
        if (got == sizeof(val)) return val ? L"On" : L"Off";
    }
    return L"Unknown";
}

static bool EnablePrivilege(const wchar_t* name)
{
    HANDLE tok = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &tok)) return false;
    LUID luid{};
    bool ok = false;
    if (LookupPrivilegeValueW(nullptr, name, &luid)) {
        TOKEN_PRIVILEGES tp{};
        tp.PrivilegeCount = 1;
        tp.Privileges[0].Luid = luid;
        tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        if (AdjustTokenPrivileges(tok, FALSE, &tp, 0, nullptr, nullptr) &&
            GetLastError() == ERROR_SUCCESS) {
            ok = true;
        }
    }
    CloseHandle(tok);
    return ok;
}

static bool StageMokEnrollment(const std::wstring& bootSrc, std::wstring& why)
{
    // Read the MOK certificate (DER) from the boot files.
    std::wstring certPath = JoinPath(bootSrc, L"MOK.cer");
    HANDLE h = CreateFileW(certPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        why = L"could not open " + certPath + L": " + LastErr();
        return false;
    }
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(h, &sz) || sz.QuadPart <= 0 || sz.QuadPart > (1 << 20)) {
        why = L"the MOK certificate file has an unexpected size";
        CloseHandle(h);
        return false;
    }
    std::vector<unsigned char> cert((size_t)sz.QuadPart);
    DWORD got = 0;
    if (!ReadFile(h, cert.data(), (DWORD)cert.size(), &got, nullptr) || got != cert.size()) {
        why = L"could not read " + certPath + L": " + LastErr();
        CloseHandle(h);
        return false;
    }
    CloseHandle(h);

    // Build the EFI_SIGNATURE_LIST payload for MokNew.
    const unsigned char sigType[16] = { 0xa1,0x59,0xc0,0xa5, 0xe4,0x94, 0xa7,0x4a,
                                       0x87,0xb5,0xab,0x15, 0x5c,0x2b,0xf0,0x72 };
    uint32_t signatureSize = (uint32_t)(16 + cert.size());
    uint32_t signatureListSize = 16 + 12 + signatureSize;
    uint32_t signatureHeaderSize = 0;
    std::vector<unsigned char> payload;
    payload.reserve(signatureListSize);
    payload.insert(payload.end(), sigType, sigType + 16);
    payload.push_back((unsigned char)(signatureListSize & 0xFF));
    payload.push_back((unsigned char)((signatureListSize >> 8) & 0xFF));
    payload.push_back((unsigned char)((signatureListSize >> 16) & 0xFF));
    payload.push_back((unsigned char)((signatureListSize >> 24) & 0xFF));
    payload.push_back((unsigned char)(signatureHeaderSize & 0xFF));
    payload.push_back((unsigned char)((signatureHeaderSize >> 8) & 0xFF));
    payload.push_back((unsigned char)((signatureHeaderSize >> 16) & 0xFF));
    payload.push_back((unsigned char)((signatureHeaderSize >> 24) & 0xFF));
    payload.push_back((unsigned char)(signatureSize & 0xFF));
    payload.push_back((unsigned char)((signatureSize >> 8) & 0xFF));
    payload.push_back((unsigned char)((signatureSize >> 16) & 0xFF));
    payload.push_back((unsigned char)((signatureSize >> 24) & 0xFF));
    payload.insert(payload.end(), 16, 0); // signature owner
    payload.insert(payload.end(), cert.begin(), cert.end());

    // Password (UTF-16LE) for MokAuth.
    const wchar_t* pw = L"1";
    std::vector<unsigned char> pwBytes;
    for (const wchar_t* p = pw; *p; ++p) {
        pwBytes.push_back((unsigned char)(*p & 0xFF));
        pwBytes.push_back((unsigned char)((*p >> 8) & 0xFF));
    }

    // SHA-256(payload + password).
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    unsigned char hash[32];
    DWORD hashLen = 32;
    bool okHash = false;
    if (CryptAcquireContextW(&hProv, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) {
        if (CryptCreateHash(hProv, CALG_SHA_256, 0, 0, &hHash)) {
            if (CryptHashData(hHash, payload.data(), (DWORD)payload.size(), 0) &&
                CryptHashData(hHash, pwBytes.data(), (DWORD)pwBytes.size(), 0)) {
                if (CryptGetHashParam(hHash, HP_HASHVAL, hash, &hashLen, 0)) {
                    okHash = true;
                }
            }
            CryptDestroyHash(hHash);
        }
        CryptReleaseContext(hProv, 0);
    }
    if (!okHash) {
        why = L"could not compute the MOK password hash";
        return false;
    }

    // Windows needs SeSystemEnvironmentPrivilege to write EFI variables.
    if (!EnablePrivilege(SE_SYSTEM_ENVIRONMENT_NAME)) {
        why = L"could not get permission to write EFI variables: " + LastErr();
        return false;
    }
    LPCWSTR guid = L"{605DAB50-E046-4300-ABB6-3DD810DD8B23}";
    DWORD attrs = 0x00000007; // NV | BS | RT
    if (!SetFirmwareEnvironmentVariableExW(L"MokNew", guid, payload.data(),
                                           (DWORD)payload.size(), attrs)) {
        why = L"could not write MokNew: " + LastErr();
        return false;
    }
    if (!SetFirmwareEnvironmentVariableExW(L"MokAuth", guid, hash, 32, attrs)) {
        why = L"could not write MokAuth: " + LastErr();
        return false;
    }
    return true;
}

struct DriveInfo {
    bool exists = false;
    bool ntfs = false;
    bool fixed = false;
    unsigned long long totalBytes = 0;
    unsigned long long freeBytes = 0;
};

static DriveInfo GetDriveInfo(const std::wstring& drive)
{
    DriveInfo info;
    std::wstring root = drive + L"\\";
    wchar_t fs[MAX_PATH + 1] = L"";
    if (GetVolumeInformationW(root.c_str(), nullptr, 0, nullptr, nullptr, nullptr, fs, MAX_PATH)) {
        info.exists = true;
        info.ntfs = IEquals(fs, L"NTFS");
    }
    UINT dt = GetDriveTypeW(root.c_str());
    info.fixed = (dt == DRIVE_FIXED);
    ULARGE_INTEGER avail{}, total{}, freeTotal{};
    if (GetDiskFreeSpaceExW(root.c_str(), &avail, &total, &freeTotal)) {
        info.totalBytes = total.QuadPart;
        info.freeBytes = freeTotal.QuadPart;
    }
    return info;
}

static std::wstring NormalizeDriveLetter(const std::wstring& in)
{
    size_t i = 0, n = in.size();
    while (i < n && (in[i] == L' ' || in[i] == L'\t')) ++i;
    if (i >= n) Fail(L"The drive '" + in + L"' is not a drive letter such as C:.");
    wchar_t c = in[i];
    if (!((c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z'))) {
        Fail(L"The drive '" + in + L"' is not a drive letter such as C:.");
    }
    if (c >= L'a' && c <= L'z') c = (wchar_t)(c - L'a' + L'A');
    ++i;
    if (i < n && in[i] == L':') ++i;
    if (i < n && (in[i] == L'\\' || in[i] == L'/')) ++i;
    while (i < n && (in[i] == L' ' || in[i] == L'\t')) ++i;
    if (i != n) Fail(L"The drive '" + in + L"' is not a drive letter such as C:.");
    return std::wstring(1, c) + L":";
}

static bool IsValidUserName(const std::wstring& s)
{
    if (s.empty() || s.size() > 31) return false;
    if (!(s[0] >= L'a' && s[0] <= L'z')) return false;
    for (size_t i = 1; i < s.size(); ++i) {
        wchar_t c = s[i];
        bool ok = (c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9') || c == L'_' || c == L'-';
        if (!ok) return false;
    }
    return true;
}

static bool IsValidHostName(const std::wstring& s)
{
    if (s.empty() || s.size() > 63) return false;
    auto isAlnum = [](wchar_t c) {
        return (c >= L'a' && c <= L'z') || (c >= L'A' && c <= L'Z') || (c >= L'0' && c <= L'9');
    };
    if (!isAlnum(s.front()) || !isAlnum(s.back())) return false;
    for (wchar_t c : s) {
        if (!isAlnum(c) && c != L'-') return false;
    }
    return true;
}

static std::wstring MakeZubiConfig(const std::wstring& user, const std::wstring& fullname,
                                   const std::wstring& hostname, const std::wstring& password,
                                   long long sizeMB)
{
    return L"# Written by Install-ZanOS.exe. Do not edit.\n"
           L"username=" + user + L"\n"
           L"fullname=" + fullname + L"\n"
           L"hostname=" + hostname + L"\n"
           L"password=" + password + L"\n"
           L"size_mb=" + std::to_wstring(sizeMB) + L"\n";
}

// Parse a version string such as "6.12.122" into numeric parts.
static std::vector<int> ParseVersionParts(const std::wstring& s)
{
    std::vector<int> parts;
    size_t i = 0, n = s.size();
    while (i < n) {
        while (i < n && !(s[i] >= L'0' && s[i] <= L'9')) ++i;
        if (i >= n) break;
        size_t j = i;
        while (j < n && s[j] >= L'0' && s[j] <= L'9') ++j;
        try { parts.push_back(std::stoi(s.substr(i, j - i))); } catch (...) { parts.push_back(0); }
        i = j;
    }
    return parts;
}

static bool VersionLess(const std::wstring& a, const std::wstring& b)
{
    std::vector<int> va = ParseVersionParts(a);
    std::vector<int> vb = ParseVersionParts(b);
    size_t n = std::max(va.size(), vb.size());
    for (size_t i = 0; i < n; ++i) {
        int x = (i < va.size()) ? va[i] : 0;
        int y = (i < vb.size()) ? vb[i] : 0;
        if (x != y) return x < y;
    }
    return a < b;
}

// Find the Zubi kernel on a disc folder (highest versioned vmlinuz-* with a
// matching initrd.img-*). Returns true and sets the file names on success.
static bool FindZubiKernelOnDisc(const std::wstring& discRoot, std::wstring& kernelName,
                                 std::wstring& initrdName)
{
    std::wstring dir = JoinPath(discRoot, L"live");
    std::vector<std::wstring> cands;
    WIN32_FIND_DATAW fd{};
    HANDLE h = FindFirstFileW((FsPath(dir) + L"\\vmlinuz-*").c_str(), &fd);
    if (h != INVALID_HANDLE_VALUE) {
        do {
            if (!(fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                cands.push_back(fd.cFileName);
            }
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
    std::sort(cands.begin(), cands.end(), VersionLess);
    for (int i = (int)cands.size() - 1; i >= 0; --i) {
        const std::wstring& kn = cands[i];
        const std::wstring prefix = L"vmlinuz-";
        if (kn.size() <= prefix.size() || kn.substr(0, prefix.size()) != prefix) continue;
        std::wstring suffix = kn.substr(prefix.size());
        std::wstring in = L"initrd.img-" + suffix;
        if (FileExists(JoinPath(dir, in))) {
            kernelName = kn;
            initrdName = in;
            return true;
        }
    }
    return false;
}

static const GUID kEspGuid = { 0xc12a7328, 0xf81f, 0x11d2,
                               { 0xba, 0x4b, 0x00, 0xa0, 0xc9, 0x3e, 0xc9, 0x3b } };

static std::wstring FindEspVolume()
{
    wchar_t volName[MAX_PATH + 1];
    HANDLE fv = FindFirstVolumeW(volName, MAX_PATH);
    if (fv == INVALID_HANDLE_VALUE) {
        Fail(L"Could not look for the EFI System Partition: " + LastErr());
    }
    std::wstring found;
    do {
        std::wstring v = volName; // ends with a backslash
        std::wstring dev = v;
        if (!dev.empty() && dev.back() == L'\\') dev.pop_back();
        HANDLE vh = CreateFileW(dev.c_str(), 0, FILE_SHARE_READ | FILE_SHARE_WRITE,
                                nullptr, OPEN_EXISTING, 0, nullptr);
        if (vh == INVALID_HANDLE_VALUE) {
            vh = CreateFileW(dev.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                             nullptr, OPEN_EXISTING, 0, nullptr);
        }
        if (vh != INVALID_HANDLE_VALUE) {
            PARTITION_INFORMATION_EX pie{};
            DWORD br = 0;
            if (DeviceIoControl(vh, IOCTL_DISK_GET_PARTITION_INFO_EX, nullptr, 0, &pie, sizeof(pie),
                                &br, nullptr)) {
                if (pie.PartitionStyle == PARTITION_STYLE_GPT &&
                    IsEqualGUID(pie.Gpt.PartitionType, kEspGuid)) {
                    found = v;
                }
            }
            CloseHandle(vh);
        }
        if (!found.empty()) break;
    } while (FindNextVolumeW(fv, volName, MAX_PATH));
    FindVolumeClose(fv);
    return found;
}

static std::wstring MountEsp()
{
    std::wstring vol = FindEspVolume();
    if (vol.empty()) Fail(L"Could not find the EFI System Partition.");
    DWORD mask = GetLogicalDrives();
    DWORD lastErr = 0;
    for (wchar_t c = L'Z'; c >= L'C'; --c) {
        if (mask & (1u << (c - L'A'))) continue;
        std::wstring mp;
        mp.push_back(c);
        mp += L":\\";
        if (SetVolumeMountPointW(mp.c_str(), vol.c_str())) {
            return std::wstring(1, c) + L":";
        }
        lastErr = GetLastError();
    }
    Fail(L"No free drive letter is available to open the EFI System Partition." +
         (lastErr ? (L" " + Win32Err(lastErr)) : L""));
}

static void DismountEsp(const std::wstring& letter)
{
    if (!letter.empty()) {
        std::wstring mp = letter + L"\\";
        DeleteVolumeMountPointW(mp.c_str());
    }
}

static void RebootComputer()
{
    HANDLE tok = nullptr;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &tok)) {
        LUID luid{};
        if (LookupPrivilegeValueW(nullptr, SE_SHUTDOWN_NAME, &luid)) {
            TOKEN_PRIVILEGES tp{};
            tp.PrivilegeCount = 1;
            tp.Privileges[0].Luid = luid;
            tp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
            AdjustTokenPrivileges(tok, FALSE, &tp, 0, nullptr, nullptr);
        }
        CloseHandle(tok);
    }
    wchar_t msg[] = L"ZanOS Zubi: the computer restarts to finish the install.";
    if (!InitiateSystemShutdownExW(nullptr, msg, 15, FALSE, TRUE,
                                   SHTDN_REASON_MAJOR_APPLICATION | SHTDN_REASON_MINOR_INSTALLATION |
                                       SHTDN_REASON_FLAG_PLANNED)) {
        Fail(L"Could not restart the computer: " + LastErr());
    }
}

// ------------------------------------------------------------
//  Self-test
// ------------------------------------------------------------
// ------------------------------------------------------------
//  Logs, diagnostics and BitLocker
// ------------------------------------------------------------
static std::wstring ProgramDataZubiDir()
{
    wchar_t buf[32768];
    DWORD n = GetEnvironmentVariableW(L"ProgramData", buf, 32768);
    std::wstring base = (n > 0 && n < 32768) ? std::wstring(buf, n) : L"C:\\ProgramData";
    return JoinPath(base, L"ZanOS");
}

static void OpenZubiLog(const wchar_t* name)
{
    if (g_logHandle != INVALID_HANDLE_VALUE) {
        CloseHandle(g_logHandle);
        g_logHandle = INVALID_HANDLE_VALUE;
    }
    try {
        std::wstring dir = ProgramDataZubiDir();
        MakeDirs(dir);
        g_logPath = JoinPath(dir, name);
        g_logHandle = CreateFileW(FsPath(g_logPath).c_str(), FILE_APPEND_DATA,
                                  FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_ALWAYS,
                                  FILE_ATTRIBUTE_NORMAL, nullptr);
    } catch (...) {
        g_logHandle = INVALID_HANDLE_VALUE;
        g_logPath.clear();
    }
}

static void CloseZubiLog()
{
    if (g_logHandle != INVALID_HANDLE_VALUE) {
        CloseHandle(g_logHandle);
        g_logHandle = INVALID_HANDLE_VALUE;
    }
}

static std::wstring ReadTextFileSafe(const std::wstring& path)
{
    HANDLE h = CreateFileW(FsPath(path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE,
                           nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return L"";
    std::string bytes;
    char buf[4096];
    DWORD n = 0;
    while (ReadFile(h, buf, sizeof(buf), &n, nullptr) && n > 0) {
        bytes.append(buf, n);
        if (bytes.size() > (4u << 20)) break;
    }
    CloseHandle(h);
    return BytesToWide(bytes);
}

enum class BitLockerProt { Off, On, Unknown };

struct BitLockerStatus {
    BitLockerProt prot = BitLockerProt::Unknown;
    std::wstring output;
};

static BitLockerProt ParseBitLockerStatus(const std::wstring& text)
{
    std::wstring lo = Lower(text);
    // BitLocker is not available on the volume (for example, device
    // encryption is prevented by policy). Then there is nothing to suspend.
    if (lo.find(L"not a valid bitlocker volume") != std::wstring::npos ||
        lo.find(L"could not be opened by bitlocker") != std::wstring::npos ||
        lo.find(L"is not encrypted") != std::wstring::npos ||
        lo.find(L"not encrypted") != std::wstring::npos) {
        return BitLockerProt::Off;
    }
    if (lo.find(L"protection off") != std::wstring::npos) return BitLockerProt::Off;
    if (lo.find(L"protection on") != std::wstring::npos) return BitLockerProt::On;
    return BitLockerProt::Unknown;
}

static BitLockerStatus GetBitLockerStatus(const std::wstring& drive)
{
    BitLockerStatus bs;
    DWORD prevent = 0;
    if (RegGetDword(HKEY_LOCAL_MACHINE, L"SYSTEM\\CurrentControlSet\\Control\\BitLocker",
                    L"PreventDeviceEncryption", prevent) && prevent != 0) {
        bs.prot = BitLockerProt::Off;
        return bs;
    }
    try {
        ProcResult r = RunCapture(SystemExe(L"manage-bde.exe"), L"-status " + drive);
        bs.output = r.output;
        bs.prot = ParseBitLockerStatus(r.output);
    } catch (const ZubiError& e) {
        bs.output = e.msg;
    }
    return bs;
}

static bool SuspendBitLocker(const std::wstring& drive, std::wstring& output)
{
    try {
        ProcResult r = RunCapture(SystemExe(L"manage-bde.exe"),
                                  L"-protectors -disable " + drive + L" -rebootcount 2");
        output = r.output;
        return r.exitCode == 0;
    } catch (const ZubiError& e) {
        output = e.msg;
        return false;
    }
}

static void ResumeBitLocker(const std::wstring& drive)
{
    try {
        ProcResult r = RunCapture(SystemExe(L"manage-bde.exe"),
                                  L"-protectors -enable " + drive);
        if (r.exitCode != 0) {
            OutLine(L"Warning: could not turn BitLocker protection back on: " + Trim(r.output));
        } else {
            OutLine(L"BitLocker protection is on again.");
        }
    } catch (const ZubiError& e) {
        OutLine(L"Warning: could not turn BitLocker protection back on: " + e.msg);
    }
}

static std::wstring CommandText(const wchar_t* exeName, const std::wstring& args)
{
    try {
        ProcResult r = RunCapture(SystemExe(exeName), args);
        return L"exit code " + std::to_wstring(r.exitCode) + L"\r\n" + Trim(r.output) + L"\r\n";
    } catch (const ZubiError& e) {
        return L"(failed) " + e.msg + L"\r\n";
    }
}

static std::wstring DiagPath()
{
    return JoinPath(ProgramDataZubiDir(), L"zubi-diag.txt");
}

static void WriteDiagnostics(const std::wstring& installDrive, const std::wstring& note)
{
    try {
        std::wstring dir = ProgramDataZubiDir();
        MakeDirs(dir);
        SYSTEMTIME st{};
        GetLocalTime(&st);
        wchar_t ts[64];
        swprintf(ts, 64, L"%04d-%02d-%02d %02d:%02d:%02d", st.wYear, st.wMonth, st.wDay,
                 st.wHour, st.wMinute, st.wSecond);
        std::wstring text = L"ZanOS Zubi diagnostics\r\n";
        text += L"Time: " + std::wstring(ts) + L"\r\n";
        text += L"Firmware: " + GetFirmwareType() + L"\r\n";
        text += L"Secure Boot: " + GetSecureBootState() + L"\r\n";
        text += L"Windows drive: " + installDrive + L"\r\n";
        if (!note.empty()) text += L"Note: " + note + L"\r\n";
        if (!g_logPath.empty()) text += L"Install log: " + g_logPath + L"\r\n";
        text += L"\r\n===== manage-bde -status " + installDrive + L" =====\r\n";
        BitLockerStatus bl = GetBitLockerStatus(installDrive);
        text += bl.output.empty() ? L"(no output)\r\n" : bl.output;
        if (text.empty() || text.back() != L'\n') text += L"\r\n";
        text += L"\r\n===== bcdedit /enum firmware =====\r\n";
        text += CommandText(L"bcdedit.exe", L"/enum firmware");
        text += L"\r\n===== bcdedit /enum =====\r\n";
        text += CommandText(L"bcdedit.exe", L"/enum");
        std::wstring zdir = JoinPath(installDrive, L"ZanOS");
        const wchar_t* logs[] = { L"zubi-last-error.txt", L"zubi-boot.log" };
        for (const auto* name : logs) {
            std::wstring p = JoinPath(zdir, name);
            if (!FileExists(p)) continue;
            text += L"\r\n===== " + p + L" =====\r\n";
            std::wstring c = ReadTextFileSafe(p);
            if (c.size() > 65536) c = c.substr(c.size() - 65536);
            text += c;
            if (!c.empty() && c.back() != L'\n') text += L"\r\n";
        }
        WriteTextUtf8(DiagPath(), text);
    } catch (...) {
        // Diagnostics must never stop the install.
    }
}

static int g_selfTestFails = 0;

static void CheckW(bool ok, const std::wstring& name)
{
    OutLine((ok ? L"PASS " : L"FAIL ") + name);
    if (!ok) ++g_selfTestFails;
}

static void Check(bool ok, const char* name)
{
    std::wstring n;
    for (const char* p = name; *p; ++p) n.push_back((wchar_t)(unsigned char)*p);
    CheckW(ok, n);
}

static bool DriveThrows(const wchar_t* s)
{
    try {
        NormalizeDriveLetter(s);
    } catch (const ZubiError&) {
        return true;
    }
    return false;
}

static int RunSelfTest()
{
    g_selfTestFails = 0;
    Check(NormalizeDriveLetter(L"c:") == L"C:", "normalize c:");
    Check(NormalizeDriveLetter(L" C:\\ ") == L"C:", "normalize C:\\");
    Check(DriveThrows(L"C:\\ZanOS"), "reject a path as a drive");
    Check(IsValidUserName(L"zanos"), "user name zanos");
    Check(IsValidUserName(L"alice-1_x"), "user name alice-1_x");
    Check(!IsValidUserName(L"Alice"), "reject uppercase user name");
    Check(!IsValidUserName(L"1alice"), "reject leading digit");
    Check(!IsValidUserName(L"-alice"), "reject leading dash");
    Check(IsValidHostName(L"zanos-pc"), "host name zanos-pc");
    Check(!IsValidHostName(L"-zanos"), "reject leading dash host name");
    Check(!IsValidHostName(L"zanos pc"), "reject space host name");
    Check(ParseBcdGuid(L"The entry was successfully copied to {12345678-abcd-1234-abcd-1234567890ab}.") ==
              L"{12345678-abcd-1234-abcd-1234567890ab}",
          "read BCD GUID");
    Check(ParseBcdGuid(L"no guid here").empty(), "no GUID");
    Check(ParseBitLockerStatus(L"Protection Status: Protection On") == BitLockerProt::On,
          "BitLocker protection on");
    Check(ParseBitLockerStatus(L"Protection Status: Protection Off") == BitLockerProt::Off,
          "BitLocker protection off");
    Check(ParseBitLockerStatus(L"Fully Encrypted") == BitLockerProt::Unknown,
          "BitLocker status unknown");
    Check(QuoteArg(L"C:\\Program Files\\ZanOS") == L"\"C:\\Program Files\\ZanOS\"",
          "quote path with spaces");
    std::wstring cfg = MakeZubiConfig(L"alice", L"Alice Smith", L"alice-pc", L"s3cret=", 24576);
    Check(cfg.find(L"username=alice\n") != std::wstring::npos, "config user line");
    Check(cfg.find(L"fullname=Alice Smith\n") != std::wstring::npos, "config full name line");
    Check(cfg.find(L"hostname=alice-pc\n") != std::wstring::npos, "config host name line");
    Check(cfg.find(L"password=s3cret=\n") != std::wstring::npos, "config password line with equals sign");
    Check(cfg.find(L"size_mb=24576\n") != std::wstring::npos, "config size line");
    if (g_selfTestFails > 0) {
        OutLine(L"Self-test failed: " + std::to_wstring(g_selfTestFails) + L" check(s).");
        return 1;
    }
    OutLine(L"Self-test OK.");
    return 0;
}

// ------------------------------------------------------------
//  Shared program options
// ------------------------------------------------------------
struct Options {
    bool dryRun = false;
    bool selfTest = false;
    bool force = false;
    bool relocated = false;
    bool noReboot = false;
    bool diagnose = false;
    bool help = false;
    std::wstring isoPath;
    std::wstring discRoot;
    bool fromDisc = false;
    std::wstring installDrive;
    std::wstring userName;
    std::wstring fullName;
    std::wstring computerName;
    long long sizeGB = 24;
    bool sizeGBSet = false;
    std::wstring password;
    bool havePassword = false;
};

// Wizard state. In wizard mode the pages collect the options, then the worker
// runs without any input prompts.
static bool g_wizardMode = false;
static bool g_wizardIsUninstall = false;
static Options g_wizardOptions;

static void UiProgress(int pct, const std::wstring& status)
{
    if (!g_wizardMode || !g_hwndMain) return;
    // Marshal the text to the UI thread. SendMessageW would block the worker
    // until the UI thread runs; PostMessage keeps the worker free.
    std::wstring* s = new std::wstring(status);
    if (!PostMessageW(g_hwndMain, WM_ZUBI_PROGRESS, (WPARAM)pct, (LPARAM)s)) {
        delete s;
    }
}

static bool NextValue(int argc, wchar_t** argv, int& i, std::wstring& out)
{
    if (i + 1 >= argc) return false;
    out = argv[++i];
    return true;
}

// ------------------------------------------------------------
//  INSTALLER
// ------------------------------------------------------------

struct InstallState {
    bool installing = false;
    bool targetCreated = false;
    std::wstring createdGuid;
    bool espWritten = false;
    std::wstring espDirRel = L"EFI\\ZanOS";
    bool rootZubildrWritten = false;
    bool bitlockerSuspended = false;
    std::wstring bitlockerDrive;
};

static void ShowInstallHelp()
{
    OutLine(L"Install ZanOS inside Windows (Zubi)");
    OutLine(L"");
    OutLine(L"  Install-ZanOS.exe [options]");
    OutLine(L"    --iso PATH            Path to the ZanOS ISO file.");
    OutLine(L"    --install-drive D:    Windows NTFS drive (default: the system drive).");
    OutLine(L"    --user NAME           ZanOS user name (lowercase letters, numbers, - and _).");
    OutLine(L"    --full-name NAME      Full name of the ZanOS user.");
    OutLine(L"    --computer-name NAME  ZanOS computer name.");
    OutLine(L"    --size-gb N           Size of the ZanOS disk file in GB, 20 or more (default 24).");
    OutLine(L"    --no-reboot           Do not restart the computer after the copy.");
    OutLine(L"    --dry-run             Open the ISO and show the steps; change nothing.");
    OutLine(L"    --selftest            Test the program itself; change nothing.");
    OutLine(L"    --diagnose            Write a diagnostics file (BitLocker, boot entries, Zubi logs); change nothing.");
    OutLine(L"    --help                Show this text.");
}

static bool ParseInstallArgs(int argc, wchar_t** argv, Options& o)
{
    for (int i = 1; i < argc; ++i) {
        std::wstring a = argv[i];
        std::wstring v;
        if (IEquals(a, L"--dry-run")) {
            o.dryRun = true;
        } else if (IEquals(a, L"--selftest")) {
            o.selfTest = true;
        } else if (IEquals(a, L"--diagnose")) {
            o.diagnose = true;
        } else if (IEquals(a, L"--no-reboot")) {
            o.noReboot = true;
        } else if (IEquals(a, L"--relocated")) {
            o.relocated = true;
        } else if (IEquals(a, L"--help") || IEquals(a, L"-h")) {
            o.help = true;
        } else if (IEquals(a, L"--iso")) {
            if (!NextValue(argc, argv, i, o.isoPath)) Fail(L"--iso needs a path.");
        } else if (IEquals(a, L"--install-drive")) {
            if (!NextValue(argc, argv, i, o.installDrive)) Fail(L"--install-drive needs a drive letter.");
        } else if (IEquals(a, L"--user")) {
            if (!NextValue(argc, argv, i, o.userName)) Fail(L"--user needs a name.");
        } else if (IEquals(a, L"--full-name")) {
            if (!NextValue(argc, argv, i, o.fullName)) Fail(L"--full-name needs a name.");
        } else if (IEquals(a, L"--computer-name")) {
            if (!NextValue(argc, argv, i, o.computerName)) Fail(L"--computer-name needs a name.");
        } else if (IEquals(a, L"--size-gb")) {
            if (!NextValue(argc, argv, i, v)) Fail(L"--size-gb needs a number.");
            try {
                size_t used = 0;
                long n = std::stol(v, &used);
                if (used != v.size()) throw 1;
                o.sizeGB = (int)n;
                o.sizeGBSet = true;
            } catch (...) {
                Fail(L"The disk size '" + v + L"' is not a number.");
            }
        } else {
            Fail(L"Unknown option: " + a + L"\nUse --help for the options.");
        }
    }
    return true;
}

static std::wstring DefaultUserName()
{
    wchar_t buf[256];
    DWORD n = GetEnvironmentVariableW(L"USERNAME", buf, 256);
    std::wstring s = (n > 0 && n < 256) ? Lower(std::wstring(buf, n)) : L"";
    std::wstring f;
    for (wchar_t c : s) {
        if ((c >= L'a' && c <= L'z') || (c >= L'0' && c <= L'9') || c == L'_' || c == L'-') f.push_back(c);
    }
    if (!IsValidUserName(f)) return L"zanos";
    return f;
}

static std::wstring FindIsoFile(const std::wstring& exeDir)
{
    const wchar_t* names[] = { L"ZanOS-1.3-amd64-workstation-server.iso" };
    std::vector<std::wstring> folders;
    folders.push_back(exeDir);
    folders.push_back(CurrentDir());
    wchar_t prof[32768];
    DWORD n = GetEnvironmentVariableW(L"USERPROFILE", prof, 32768);
    if (n > 0 && n < 32768) folders.push_back(JoinPath(std::wstring(prof, n), L"Downloads"));
    for (const auto& folder : folders) {
        for (const auto* name : names) {
            std::wstring c = JoinPath(folder, name);
            if (FileExists(c)) return FullPath(c);
        }
    }
    return L"";
}

static bool FindZanOSDisc(const std::wstring& exeDir, std::wstring& discRoot)
{
    std::vector<std::wstring> candidates;
    candidates.push_back(exeDir);
    size_t i = exeDir.find_last_of(L"\\/");
    if (i != std::wstring::npos) candidates.push_back(exeDir.substr(0, i));
    if (exeDir.size() >= 2 && exeDir[1] == L':') {
        candidates.push_back(exeDir.substr(0, 2) + L"\\");
    }
    for (const auto& c : candidates) {
        if (FileExists(JoinPath(c, L"live\\filesystem.squashfs"))) {
            discRoot = c;
            return true;
        }
    }
    return false;
}

static std::vector<std::wstring> FindZanOSBcdGuids();

static void RollbackInstall(const InstallState& st, const std::wstring& installDrive,
                            const std::wstring& installDir)
{
    OutLine(L"Removing the partial install...");
    std::vector<std::wstring> guids;
    if (!st.createdGuid.empty()) guids.push_back(st.createdGuid);
    for (const auto& g : FindZanOSBcdGuids()) {
        if (std::find(guids.begin(), guids.end(), g) == guids.end()) guids.push_back(g);
    }
    for (const auto& g : guids) {
        try { RunBcd({ L"/delete", g, L"/f" }); } catch (...) {}
    }
    if (st.espWritten) {
        try {
            std::wstring esp = MountEsp();
            try {
                TryDeleteTree(JoinPath(esp, st.espDirRel));
            } catch (...) {
            }
            DismountEsp(esp);
        } catch (...) {
        }
    }
    if (st.rootZubildrWritten) {
        DeleteFileW(FsPath(JoinPath(installDrive, L"wubildr")).c_str());
        DeleteFileW(FsPath(JoinPath(installDrive, L"wubildr.mbr")).c_str());
    }
    TryDeleteTree(installDir);
    RegDeleteTreeIfExists(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ZanOS\\Zubi");
    RegDeleteTreeIfExists(HKEY_LOCAL_MACHINE,
                          L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\ZanOS-Zubi");
    RegDeleteKeyIfEmpty(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ZanOS");
    DeleteFileW(FsPath(JoinPath(installDrive, L"ZanOS.install.lock")).c_str());
    DeleteFileW(FsPath(JoinPath(installDir, L"install.state")).c_str());
    DeleteFileW(FsPath(JoinPath(installDir, L"install.complete")).c_str());
    if (st.bitlockerSuspended && !st.bitlockerDrive.empty()) {
        try {
            ResumeBitLocker(st.bitlockerDrive);
        } catch (...) {
        }
    }
    OutLine(L"The partial install was removed.");
}

// Find every BCD entry whose description is "ZanOS 1.3". Used to clean up
// a partial or interrupted install when the saved GUID is missing.
static std::vector<std::wstring> FindZanOSBcdGuids()
{
    std::vector<std::wstring> guids;
    const wchar_t* cmds[2] = { L"/enum", L"/enum firmware" };
    for (int c = 0; c < 2; ++c) {
        ProcResult r = RunCapture(BcdExe(), cmds[c]);
        std::wstring curGuid;
        bool curZanos = false;
        auto flush = [&]() {
            if (!curGuid.empty() && curZanos) guids.push_back(curGuid);
            curGuid.clear();
            curZanos = false;
        };
        std::wistringstream ss(r.output);
        std::wstring line;
        while (std::getline(ss, line)) {
            std::wstring t = Trim(line);
            if (t.empty()) {
                flush();
                continue;
            }
            if (t.rfind(L"identifier", 0) == 0) {
                flush();
                size_t b = t.find(L'{');
                size_t e = t.find(L'}');
                if (b != std::wstring::npos && e != std::wstring::npos && e > b) {
                    curGuid = t.substr(b, e - b + 1);
                }
            } else if (t.rfind(L"description", 0) == 0) {
                if (t.find(L"ZanOS") != std::wstring::npos) curZanos = true;
            } else if (t.rfind(L"path", 0) == 0) {
                std::wstring lo = Lower(t);
                if (lo.find(L"\\efi\\zanos\\") != std::wstring::npos ||
                    lo.find(L"\\zanos\\winboot\\") != std::wstring::npos) {
                    curZanos = true;
                }
            }
        }
        flush();
    }
    std::sort(guids.begin(), guids.end());
    guids.erase(std::unique(guids.begin(), guids.end()), guids.end());
    return guids;
}

// Remove a partial or interrupted install completely, so Windows stays bootable.
static void RollbackPartialInstall(const std::wstring& installDrive, const std::wstring& installDir)
{
    OutLine(L"Removing the partial install...");
    for (const auto& g : FindZanOSBcdGuids()) {
        try { RunBcd({ L"/delete", g, L"/f" }); } catch (...) {}
    }
    try {
        std::wstring esp = MountEsp();
        try { TryDeleteTree(JoinPath(esp, L"EFI\\ZanOS")); } catch (...) {}
        DismountEsp(esp);
    } catch (...) {}
    DeleteFileW(FsPath(JoinPath(installDrive, L"wubildr")).c_str());
    DeleteFileW(FsPath(JoinPath(installDrive, L"wubildr.mbr")).c_str());
    TryDeleteTree(installDir);
    RegDeleteTreeIfExists(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ZanOS\\Zubi");
    RegDeleteTreeIfExists(HKEY_LOCAL_MACHINE,
                          L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\ZanOS-Zubi");
    RegDeleteKeyIfEmpty(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ZanOS");
    DeleteFileW(FsPath(JoinPath(installDrive, L"ZanOS.install.lock")).c_str());
    OutLine(L"The partial install was removed.");
}

struct InstallLock {
    std::wstring path;
    HANDLE h = INVALID_HANDLE_VALUE;
    bool acquired = false;
    InstallLock(const std::wstring& installDrive)
    {
        path = JoinPath(installDrive, L"ZanOS.install.lock");
        if (FileExists(path)) {
            // Check if stale.
            HANDLE rh = CreateFileW(FsPath(path).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            bool stale = true;
            if (rh != INVALID_HANDLE_VALUE) {
                char buf[64] = { 0 };
                DWORD n = 0;
                if (ReadFile(rh, buf, 63, &n, nullptr) && n > 0) {
                    buf[n] = '\0';
                    try {
                        DWORD pid = (DWORD)std::stoul(std::string(buf, n));
                        HANDLE ph = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
                        if (ph) { CloseHandle(ph); stale = false; }
                        else if (GetLastError() != ERROR_INVALID_PARAMETER) stale = false;
                    } catch (...) { stale = true; }
                }
                CloseHandle(rh);
            }
            if (stale) DeleteFileW(FsPath(path).c_str());
        }
        h = CreateFileW(FsPath(path).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                        FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            acquired = true;
            std::string pidStr = std::to_string(GetCurrentProcessId());
            DWORD w = 0;
            WriteFile(h, pidStr.c_str(), (DWORD)pidStr.size(), &w, nullptr);
        }
    }
    ~InstallLock()
    {
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        if (acquired) DeleteFileW(FsPath(path).c_str());
    }
};

static std::wstring BytesToHex(const std::vector<BYTE>& b)
{
    static const wchar_t* hex = L"0123456789abcdef";
    std::wstring out;
    out.reserve(b.size() * 2);
    for (BYTE x : b) {
        out.push_back(hex[x >> 4]);
        out.push_back(hex[x & 0x0F]);
    }
    return out;
}

static std::wstring Sha256File(const std::wstring& path)
{
    HCRYPTPROV prov = 0;
    if (!CryptAcquireContextW(&prov, nullptr, nullptr, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) {
        Fail(L"Could not open the crypto provider: " + LastErr());
    }
    HCRYPTHASH hash = 0;
    if (!CryptCreateHash(prov, CALG_SHA_256, 0, 0, &hash)) {
        CryptReleaseContext(prov, 0);
        Fail(L"Could not create a SHA-256 hash: " + LastErr());
    }
    HANDLE h = CreateFileW(FsPath(path).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                           OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        CryptDestroyHash(hash);
        CryptReleaseContext(prov, 0);
        Fail(L"Could not open " + path + L": " + LastErr());
    }
    std::vector<char> buf(1 << 20);
    for (;;) {
        DWORD got = 0;
        if (!ReadFile(h, buf.data(), (DWORD)buf.size(), &got, nullptr)) {
            DWORD e = GetLastError();
            CloseHandle(h);
            CryptDestroyHash(hash);
            CryptReleaseContext(prov, 0);
            Fail(L"Could not read " + path + L": " + Win32Err(e));
        }
        if (got == 0) break;
        if (!CryptHashData(hash, (const BYTE*)buf.data(), got, 0)) {
            DWORD e = GetLastError();
            CloseHandle(h);
            CryptDestroyHash(hash);
            CryptReleaseContext(prov, 0);
            Fail(L"Could not hash " + path + L": " + Win32Err(e));
        }
    }
    CloseHandle(h);
    DWORD len = 0;
    CryptGetHashParam(hash, HP_HASHVAL, nullptr, &len, 0);
    std::vector<BYTE> digest(len);
    if (!CryptGetHashParam(hash, HP_HASHVAL, digest.data(), &len, 0)) {
        CryptDestroyHash(hash);
        CryptReleaseContext(prov, 0);
        Fail(L"Could not read the SHA-256 of " + path + L": " + LastErr());
    }
    CryptDestroyHash(hash);
    CryptReleaseContext(prov, 0);
    return BytesToHex(digest);
}

static std::wstring ReadExpectedIsoHash(const std::wstring& exeDir, const std::wstring& isoPath = L"")
{
    const wchar_t* names[] = { L"iso.sha256", L"ZanOS-1.3-amd64-workstation-server.iso.sha256" };
    std::vector<std::wstring> dirs;
    dirs.push_back(exeDir);
    if (!isoPath.empty()) {
        size_t i = isoPath.find_last_of(L"\\/");
        std::wstring d = (i == std::wstring::npos) ? std::wstring(L".") : isoPath.substr(0, i);
        if (d != exeDir) dirs.push_back(d);
    }
    std::wstring sidecar;
    for (const std::wstring& dir : dirs) {
        for (const wchar_t* name : names) {
            std::wstring p = JoinPath(dir, name);
            if (FileExists(p)) { sidecar = p; break; }
        }
        if (!sidecar.empty()) break;
        if (!isoPath.empty()) {
            std::wstring p = isoPath + L".sha256";
            if (FileExists(p)) { sidecar = p; break; }
        }
    }
    if (sidecar.empty()) {
        return L"";
    }
    std::wifstream in(sidecar.c_str());
    std::wstringstream ss;
    ss << in.rdbuf();
    std::wstring content = ss.str();
    std::wistringstream iss(content);
    std::wstring token;
    iss >> token;
    token = Trim(token);
    if (token.size() != 64) {
        Fail(L"The sidecar file " + sidecar + L" does not contain a 64-character "
             L"SHA-256 hash.");
    }
    for (wchar_t c : token) {
        if (!((c >= L'0' && c <= L'9') || (c >= L'a' && c <= L'f') ||
              (c >= L'A' && c <= L'F'))) {
            Fail(L"The sidecar file " + sidecar + L" does not contain a valid "
                 L"SHA-256 hash.");
        }
    }
    return Lower(token);
}

static int RunInstaller(int argc, wchar_t** argv)
{
    Options o;
    ParseInstallArgs(argc, argv, o);
    if (o.diagnose) {
        if (!IsAdmin()) {
            Elevate(argc, argv);
            return 0;
        }
        OpenZubiLog(L"zubi-install.log");
        try {
            std::wstring drive = NormalizeDriveLetter(o.installDrive.empty() ? L"C:" : o.installDrive);
            WriteDiagnostics(drive, L"Diagnostics only. Nothing was changed.");
            OutLine(L"Diagnostics saved to " + DiagPath());
            if (!g_logPath.empty()) OutLine(L"Install log: " + g_logPath);
            std::wstring msg = L"Diagnostics saved to:\n" + DiagPath();
            if (!g_logPath.empty()) msg += L"\n\nInstall log:\n" + g_logPath;
            MessageBoxW(nullptr, msg.c_str(), L"ZanOS Zubi", MB_OK | MB_ICONINFORMATION);
        } catch (const ZubiError& e) {
            OutLine(L"ERROR: " + e.msg);
        }
        CloseZubiLog();
        return 0;
    }
    if (g_wizardMode) {
        o.userName = g_wizardOptions.userName;
        o.fullName = g_wizardOptions.fullName;
        o.computerName = g_wizardOptions.computerName;
        o.password = g_wizardOptions.password;
        o.havePassword = true;
        o.sizeGB = g_wizardOptions.sizeGB;
        o.sizeGBSet = true;
        o.isoPath = g_wizardOptions.isoPath;
        o.fromDisc = g_wizardOptions.fromDisc;
        o.discRoot = g_wizardOptions.discRoot;
        o.noReboot = true;
    }
    if (o.help) {
        ShowInstallHelp();
        return 0;
    }
    if (o.selfTest) {
        int rc = RunSelfTest();
        std::wstring dr;
        if (o.isoPath.empty() && FindZanOSDisc(GetExeDir(), dr)) {
            o.fromDisc = true;
            o.discRoot = dr;
        }
        if (o.fromDisc) {
            OutLine(L"Disc check: " + o.discRoot);
            {
                const wchar_t* sq = L"live\\filesystem.squashfs";
                bool ok = FileExists(JoinPath(o.discRoot, sq));
                CheckW(ok, L"Disc has " + std::wstring(sq));
                if (ok) OutLine(L"  size: " + std::to_wstring(FileSizeOf(JoinPath(o.discRoot, sq))) + L" bytes");
            }
            std::wstring zk, zi;
            if (FindZubiKernelOnDisc(o.discRoot, zk, zi)) {
                for (const std::wstring& f : { zk, zi }) {
                    std::wstring rel = L"live\\" + f;
                    bool ok = FileExists(JoinPath(o.discRoot, rel));
                    CheckW(ok, L"Disc has " + rel);
                    if (ok) OutLine(L"  size: " + std::to_wstring(FileSizeOf(JoinPath(o.discRoot, rel))) + L" bytes");
                }
            } else {
                CheckW(false, L"Disc has a versioned live\\vmlinuz-* with a matching initrd.img-*");
            }
        } else if (!o.isoPath.empty()) {
            OutLine(L"ISO check: " + o.isoPath);
            try {
                IsoImage iso;
                iso.Open(o.isoPath);
                const wchar_t* files[][2] = {
                    { L"live", L"filesystem.squashfs" },
                    { L"live", L"vmlinuz" },
                    { L"live", L"initrd.img" },
                };
                for (const auto& f : files) {
                    IsoEntry e;
                    bool ok = iso.Find({ f[0], f[1] }, e) && !e.isDir;
                    std::wstring nm = std::wstring(f[0]) + L"\\" + f[1];
                    CheckW(ok, L"ISO has " + nm);
                    if (ok) OutLine(L"  size: " + std::to_wstring(e.totalSize()) + L" bytes");
                }
                iso.Close();
            } catch (const ZubiError& e) {
                CheckW(false, L"ISO opens: " + e.msg);
            }
        }
        if (g_selfTestFails > 0) rc = 1;
        return rc;
    }

    if (!o.dryRun && !IsAdmin()) {
        Elevate(argc, argv);
        return 0;
    }

    bool dry = o.dryRun;
    if (!dry) {
        OpenZubiLog(L"zubi-install.log");
    }
    const std::wstring bootName = L"ZanOS 1.3";
    InstallState st;
    std::wstring password;
    std::wstring installDriveUsed = L"C:";
    std::wstring installDirUsed;
    int exitCode = 0;

    try {
        std::wstring installDrive = NormalizeDriveLetter(o.installDrive.empty() ? L"C:" : o.installDrive);
        installDriveUsed = installDrive;

        // Recover from a partial or interrupted previous install. Also remove
        // an older ZanOS version that never made root.disk (for example a
        // 1.2 Zubi install whose first start did not finish), so the old boot
        // entries and files do not stay next to the new install.
        if (!dry) {
            std::wstring partialDir = JoinPath(installDrive, L"ZanOS");
            std::wstring oldRoot = JoinPath(JoinPath(partialDir, L"disks"), L"root.disk");
            if (DirExists(partialDir) &&
                (!FileExists(JoinPath(partialDir, L"install.complete")) || !PathExists(oldRoot))) {
                OutLine(L"Removing the old ZanOS install in " + partialDir + L"...");
                RollbackPartialInstall(installDrive, partialDir);
            }
        }

        InstallLock installLock(installDrive);
        if (!installLock.acquired) {
            Fail(L"Another install is already running.");
        }

        OutLine();
        OutLine(L"ZanOS inside Windows (Zubi)");
        OutLine(L"============================");
        if (!g_logPath.empty()) OutLine(L"Log file: " + g_logPath);
        OutLine();

        std::wstring firmware = GetFirmwareType();
        OutLine(L"Firmware: " + firmware);
        if (firmware == L"UEFI") {
            std::wstring sb = GetSecureBootState();
            if (sb == L"On") {
                OutLine(L"Secure Boot is on. ZanOS uses a signed boot chain; on the first start,");
                OutLine(L"enrol the Machine Owner Key (MOK) when the blue MokManager screen asks.");
            }
            if (sb == L"Unknown") {
                OutLine(L"Warning: could not check Secure Boot. If it is on, enrol the MOK on the first start.");
            }
        }

        DriveInfo di = GetDriveInfo(installDrive);
        if (!di.exists) Fail(L"The drive " + installDrive + L" was not found.");
        if (!di.ntfs) Fail(L"The drive " + installDrive + L" is not NTFS. ZanOS Zubi needs an NTFS disk.");
        if (!di.fixed) Fail(L"The drive " + installDrive + L" is not a fixed disk. Use the Windows disk.");
        if (di.totalBytes < (40ULL << 30)) {
            Fail(L"The drive " + installDrive + L" is too small for Windows and ZanOS.");
        }

        if (o.sizeGB < 20) Fail(L"The ZanOS disk must be at least 20 GB.");
        double freeGB = (double)di.freeBytes / (1024.0 * 1024.0 * 1024.0);
        wchar_t numbuf[64];
        swprintf(numbuf, 64, L"%.1f", freeGB);
        OutLine(L"Drive " + installDrive + L" (NTFS): " + numbuf + L" GB free.");
        if (di.freeBytes < (unsigned long long)(o.sizeGB + 1) * (1ULL << 30)) {
            swprintf(numbuf, 64, L"%.1f", freeGB);
            Fail(L"Not enough free space on " + installDrive + L": need " +
                 std::to_wstring(o.sizeGB + 1) + L" GB (the ZanOS disk size plus 1 GB), have " +
                 numbuf + L" GB. Free some space or choose a smaller size (20 GB is the minimum).");
        }

        if (!dry) {
            WriteDiagnostics(installDrive, L"Before the install changes.");
        }

        // Account settings.
        bool prompting = !dry && !o.havePassword;
        if (o.userName.empty()) {
            std::wstring defUser = DefaultUserName();
            if (prompting) {
                for (;;) {
                    std::wstring answer = Trim(ReadLine(L"User name for ZanOS (lowercase letters, numbers, - and _) [" +
                                                        defUser + L"] "));
                    o.userName = answer.empty() ? defUser : answer;
                    if (IsValidUserName(o.userName)) break;
                    OutLine(L"Invalid user name. Use lowercase letters, numbers, - and _; start with a letter.");
                }
            } else {
                o.userName = defUser;
            }
        } else if (!IsValidUserName(o.userName)) {
            Fail(L"Invalid user name '" + o.userName +
                 L"'. Use lowercase letters, numbers, - and _; start with a letter.");
        }
        if (o.fullName.empty()) {
            if (prompting) {
                std::wstring answer = Trim(ReadLine(L"Full name [" + o.userName + L"] "));
                o.fullName = answer.empty() ? o.userName : answer;
            } else {
                o.fullName = o.userName;
            }
        }
        {
            std::wstring f;
            for (wchar_t c : o.fullName) f.push_back((c == L'\r' || c == L'\n') ? L' ' : c);
            o.fullName = Trim(f);
            if (o.fullName.empty()) o.fullName = o.userName;
        }
        if (o.computerName.empty()) {
            if (prompting) {
                for (;;) {
                    std::wstring answer = Trim(ReadLine(L"Computer name [zanos-pc] "));
                    o.computerName = answer.empty() ? L"zanos-pc" : answer;
                    if (IsValidHostName(o.computerName)) break;
                    OutLine(L"Invalid computer name. Use letters, numbers and -; start and end with a letter or number.");
                }
            } else {
                o.computerName = L"zanos-pc";
            }
        } else if (!IsValidHostName(o.computerName)) {
            Fail(L"Invalid computer name '" + o.computerName +
                 L"'. Use letters, numbers and -; start and end with a letter or number.");
        }
        if (o.havePassword) {
            password = o.password;
        } else if (prompting) {
            bool havePw = false;
            for (int attempt = 0; attempt < 5 && !havePw; ++attempt) {
                std::wstring p1 = ReadLine(L"Password for " + o.userName + L": ", true);
                if (p1.empty()) {
                    OutLine(L"The password cannot be empty. Try again.");
                    continue;
                }
                if (p1.find(L'\r') != std::wstring::npos || p1.find(L'\n') != std::wstring::npos) {
                    OutLine(L"The password cannot contain a line break. Try again.");
                    continue;
                }
                std::wstring p2 = ReadLine(L"Password for " + o.userName + L" again: ", true);
                if (p1 != p2) {
                    OutLine(L"The two passwords do not match. Try again.");
                    continue;
                }
                password = p1;
                Wipe(p1);
                Wipe(p2);
                havePw = true;
            }
            if (!havePw) Fail(L"No valid password was entered.");
        } else {
            password = L"dryrun-password";
        }
        OutLine(L"ZanOS account: " + o.userName + L" (" + o.fullName + L"), computer name " +
                o.computerName + L", disk size " + std::to_wstring(o.sizeGB) + L" GB.");

        std::wstring exeDir = GetExeDir();
        std::wstring discRoot;
        bool onDisc = FindZanOSDisc(exeDir, discRoot);
        if (o.isoPath.empty()) {
            if (onDisc) {
                o.fromDisc = true;
                o.discRoot = discRoot;
            } else {
                std::wstring found = FindIsoFile(exeDir);
                if (!found.empty()) {
                    o.isoPath = found;
                } else if (!prompting) {
                    Fail(L"Give the path to the ZanOS ISO file with --iso.");
                } else {
                    std::wstring answer = ReadLine(L"Path to the ZanOS ISO file: ");
                    o.isoPath = TrimLeftChars(Trim(answer), L"\"");
                    if (!o.isoPath.empty() && o.isoPath.back() == L'"') o.isoPath.pop_back();
                }
            }
        }
        if (o.fromDisc) {
            if (!FileExists(JoinPath(o.discRoot, L"live\\filesystem.squashfs"))) {
                Fail(L"The ZanOS disc does not have live\\filesystem.squashfs. Use a valid ZanOS ISO.");
            }
            OutLine(L"ZanOS disc: " + o.discRoot);
        } else {
            if (!FileExists(o.isoPath)) {
                Fail(L"The ZanOS ISO file was not found: " + o.isoPath);
            }
            o.isoPath = FullPath(o.isoPath);
            OutLine(L"ISO: " + o.isoPath);
            OutLine(L"Checking the ISO hash (this takes a few minutes)...");
            std::wstring isoHash = Sha256File(o.isoPath);
            std::wstring expectedIsoHash = ReadExpectedIsoHash(exeDir, o.isoPath);
            if (expectedIsoHash.empty()) {
                OutLine(L"No ISO sidecar file (iso.sha256) was found; skipping the ISO hash check.");
            } else if (Lower(isoHash) != expectedIsoHash) {
                Fail(L"The ISO file is not the ZanOS 1.3 Workstation & Server Edition ISO. "
                     L"Expected SHA-256 " + expectedIsoHash + L", but got " + isoHash +
                     L". Use the ZanOS ISO from the download page.");
            }
            OutLine(L"ISO hash OK.");
        }

        std::wstring bootSrc = JoinPath(exeDir, L"boot");
        const wchar_t* needBoot[] = { L"install.cfg", L"wubildr.cfg", L"wubildr", L"wubildr.mbr", L"shimx64.efi", L"mmx64.efi", L"grubx64.efi", L"MOK.cer" };
        for (const auto* need : needBoot) {
            if (!FileExists(JoinPath(bootSrc, need))) {
                Fail(L"A boot file is missing from the installer folder: boot\\" + std::wstring(need) +
                     L". Unpack the ZanOS Zubi files again.");
            }
        }
        std::wstring uninstallExeSrc = JoinPath(exeDir, L"Uninstall-ZanOS.exe");
        if (!FileExists(uninstallExeSrc)) {
            Fail(L"A program file is missing from the installer folder: Uninstall-ZanOS.exe. Unpack the ZanOS Zubi files again.");
        }

        std::wstring installDir = JoinPath(installDrive, L"ZanOS");
        installDirUsed = installDir;
        std::wstring diskFile = JoinPath(JoinPath(installDir, L"disks"), L"root.disk");
        if (PathExists(diskFile)) {
            Fail(L"ZanOS is already installed in " + diskFile +
                 L". Start ZanOS from the boot menu, or run Uninstall-ZanOS first.");
        }

        // Open the ISO and check its files (or the ZanOS disc).
        IsoImage iso;
        IsoEntry squash{}, kernel{}, initrd{};
        if (o.fromDisc) {
            uint64_t sz = FileSizeOf(JoinPath(o.discRoot, L"live\\filesystem.squashfs"));
            double squashGB = (double)sz / (1024.0 * 1024.0 * 1024.0);
            swprintf(numbuf, 64, L"%.2f", squashGB);
            OutLine(L"Disc files found: system image " + std::wstring(numbuf) + L" GB, kernel, start image.");
        } else {
            OutLine(L"Opening the ZanOS ISO (read-only)...");
            iso.Open(o.isoPath);
            if (!iso.Find({ L"live", L"filesystem.squashfs" }, squash) || squash.isDir) {
                Fail(L"The ISO does not have live\\filesystem.squashfs. Use the ZanOS 1.3 Workstation & Server Edition ISO.");
            }
            {
                std::vector<IsoEntry> liveEntries;
                if (!iso.ListDir({ L"live" }, liveEntries)) {
                    Fail(L"The ISO does not have a live folder. Use the ZanOS 1.3 Workstation & Server Edition ISO.");
                }
                std::vector<std::wstring> kerns;
                for (const auto& e : liveEntries) {
                    if (e.isDir) continue;
                    const std::wstring prefix = L"vmlinuz-";
                    if (e.name.size() > prefix.size() && e.name.substr(0, prefix.size()) == prefix) {
                        kerns.push_back(e.name);
                    }
                }
                std::sort(kerns.begin(), kerns.end(), VersionLess);
                bool found = false;
                for (int i = (int)kerns.size() - 1; i >= 0; --i) {
                    const std::wstring& kn = kerns[i];
                    std::wstring suffix = kn.substr(std::wstring(L"vmlinuz-").size());
                    std::wstring in = L"initrd.img-" + suffix;
                    for (const auto& e : liveEntries) {
                        if (!e.isDir && IEquals(e.name, in)) {
                            // find kernel entry
                            for (const auto& ke : liveEntries) {
                                if (!ke.isDir && IEquals(ke.name, kn)) { kernel = ke; break; }
                            }
                            initrd = e;
                            found = true;
                            break;
                        }
                    }
                    if (found) break;
                }
                if (!found) {
                    Fail(L"The ISO does not have a versioned live\\vmlinuz-* with a matching initrd.img-*. Use the ZanOS 1.3 Workstation & Server Edition ISO.");
                }
            }
            double squashGB = (double)squash.totalSize() / (1024.0 * 1024.0 * 1024.0);
            swprintf(numbuf, 64, L"%.2f", squashGB);
            OutLine(L"ISO files found: system image " + std::wstring(numbuf) + L" GB, kernel, start image.");
        }
        UiProgress(10, L"ZanOS files checked.");

        if (dry) {
            OutLine();
            OutLine(L"[DryRun] No changes will be made.");
            OutLine(L"[DryRun] Would create " + installDir + L"\\install, " + installDir + L"\\winboot and " +
                    installDir + L"\\disks.");
            OutLine(L"[DryRun] Would copy the ISO files to " + installDir +
                    L"\\install (filesystem.squashfs, vmlinuz, initrd.img).");
            OutLine(L"[DryRun] Would copy boot\\install.cfg to " + installDir + L"\\winboot\\install.cfg.");
            OutLine(L"[DryRun] Would write " + installDir + L"\\zubi.conf with user " + o.userName +
                    L", computer name " + o.computerName + L", disk size " + std::to_wstring(o.sizeGB) + L" GB.");
            if (firmware == L"BIOS") {
                OutLine(L"[DryRun] Would copy boot\\wubildr to " + installDrive +
                        L"\\wubildr, boot\\wubildr.mbr to " + installDrive + L"\\wubildr.mbr and to " + installDir +
                        L"\\winboot\\wubildr.mbr.");
                OutLine(L"[DryRun] Would run: bcdedit /create /d \"" + bootName + L"\" /application bootsector");
                OutLine(L"[DryRun] Would run: bcdedit /set <new GUID> device partition=" + installDrive);
                OutLine(L"[DryRun] Would run: bcdedit /set <new GUID> path \\ZanOS\\winboot\\wubildr.mbr");
                OutLine(L"[DryRun] Would run: bcdedit /displayorder <new GUID> /addfirst");
                OutLine(L"[DryRun] Would run: bcdedit /timeout 10");
                OutLine(L"[DryRun] Would run: bcdedit /bootsequence <new GUID>");
            } else {
                OutLine(L"[DryRun] Would copy boot\\shimx64.efi, mmx64.efi, grubx64.efi and MOK.cer to the EFI System Partition: \\EFI\\ZanOS.");
                OutLine(L"[DryRun] Would run: bcdedit /copy {bootmgr} /d \"" + bootName + L"\"");
                OutLine(L"[DryRun] Would run: bcdedit /set <new GUID> path \\EFI\\ZanOS\\shimx64.efi");
                OutLine(L"[DryRun] Would run: bcdedit /set {fwbootmgr} displayorder <new GUID> /addfirst");
                OutLine(L"[DryRun] Would run: bcdedit /set {fwbootmgr} timeout 10");
                OutLine(L"[DryRun] Would run: bcdedit /set {fwbootmgr} bootsequence <new GUID>");
            }
            OutLine(L"[DryRun] Would check BitLocker on " + installDrive +
                    L" and turn it off for 2 restarts if it is on.");
            OutLine(L"[DryRun] Would write the registry keys for Uninstall-ZanOS and ZanOS-Zubi.");
            if (!o.noReboot) {
                OutLine(L"[DryRun] Would ask Windows to restart after 15 seconds.");
            } else {
                OutLine(L"[DryRun] Would not restart (NoReboot).");
            }
            OutLine(L"[DryRun] Check finished. No files or boot entries were changed.");
            if (!o.fromDisc) iso.Close();
            return 0;
        }

        OutLine();
        OutLine(L"Copying ZanOS to " + installDir + L"...");
        UiProgress(12, L"Copying ZanOS to " + installDir + L"...");
        st.installing = true;
        MakeDirs(JoinPath(installDir, L"install"));
        MakeDirs(JoinPath(installDir, L"winboot"));
        MakeDirs(JoinPath(installDir, L"disks"));
        st.targetCreated = true;

        if (o.fromDisc) {
            OutLine(L"  Copying filesystem.squashfs (about 5.2 GB, takes a few minutes)...");
            UiProgress(-1, L"Copying the system image...");
            CopyOneFile(JoinPath(o.discRoot, L"live\\filesystem.squashfs"),
                        JoinPath(JoinPath(installDir, L"install"), L"filesystem.squashfs"));
            std::wstring zubiKernelName, zubiInitrdName;
            if (!FindZubiKernelOnDisc(o.discRoot, zubiKernelName, zubiInitrdName)) {
                Fail(L"The ZanOS disc does not have a versioned live\\vmlinuz-* with a matching initrd.img-*.");
            }
            OutLine(L"  Copying vmlinuz and initrd.img...");
            UiProgress(75, L"Copying the kernel and start image...");
            CopyOneFile(JoinPath(o.discRoot, L"live\\" + zubiKernelName),
                        JoinPath(JoinPath(installDir, L"install"), L"vmlinuz"));
            CopyOneFile(JoinPath(o.discRoot, L"live\\" + zubiInitrdName),
                        JoinPath(JoinPath(installDir, L"install"), L"initrd.img"));
        } else {
            OutLine(L"  Copying filesystem.squashfs (about 5.2 GB, takes a few minutes)...");
            {
                int nextPct = 10;
                iso.CopyTo(squash, JoinPath(JoinPath(installDir, L"install"), L"filesystem.squashfs"),
                           [&](uint64_t done, uint64_t total) {
                               if (total == 0) return;
                               int pct = (int)((done * 100) / total);
                               if (pct >= nextPct) {
                                   OutLine(L"    " + std::to_wstring(nextPct) + L"%");
                                   nextPct += 10;
                               }
                               UiProgress(10 + (pct * 6) / 10, L"Copying the system image... " +
                                                                    std::to_wstring(pct) + L"%");
                           });
            }
            OutLine(L"  Copying vmlinuz and initrd.img...");
            UiProgress(75, L"Copying the kernel and start image...");
            iso.CopyTo(kernel, JoinPath(JoinPath(installDir, L"install"), L"vmlinuz"), nullptr);
            iso.CopyTo(initrd, JoinPath(JoinPath(installDir, L"install"), L"initrd.img"), nullptr);
            iso.Close();
        }
        CopyOneFile(JoinPath(bootSrc, L"install.cfg"),
                    JoinPath(JoinPath(installDir, L"winboot"), L"install.cfg"));
        OutLine(L"  Copy done.");
        UiProgress(85, L"Writing the ZanOS settings...");

        // Write the settings last, so a failed copy never starts an install.
        WriteTextUtf8(JoinPath(installDir, L"zubi.conf"),
                      MakeZubiConfig(o.userName, o.fullName, o.computerName, password, o.sizeGB * 1024));
        Wipe(password);

        // Keep the uninstaller with the install, so Settings > Apps works
        // even when the installer was started from the ISO or a ZIP folder.
        CopyOneFile(uninstallExeSrc, JoinPath(installDir, L"Uninstall-ZanOS.exe"));

        const wchar_t* regPath = L"SOFTWARE\\ZanOS\\Zubi";
        if (!dry) {
            OutLine();
            OutLine(L"Checking BitLocker before the boot menu change...");
            BitLockerStatus bl = GetBitLockerStatus(installDrive);
            if (bl.prot == BitLockerProt::Off) {
                OutLine(L"BitLocker protection is off on " + installDrive + L". No change needed.");
            } else {
                if (bl.prot == BitLockerProt::On) {
                    OutLine(L"BitLocker protection is on. Zubi turns it off for 2 restarts, so Windows does not ask for a recovery key after the boot menu change.");
                } else {
                    OutLine(L"BitLocker status could not be read. Zubi tries to turn BitLocker protection off for 2 restarts; if BitLocker is off, this does nothing.");
                }
                std::wstring blOut;
                if (SuspendBitLocker(installDrive, blOut)) {
                    st.bitlockerSuspended = true;
                    st.bitlockerDrive = installDrive;
                    OutLine(L"BitLocker protection is off for 2 restarts. Windows turns it on again by itself after the next Windows starts.");
                } else {
                    OutLine(L"Warning: could not turn BitLocker protection off. If Windows asks for a BitLocker recovery key after the restart, enter it from your Microsoft account (aka.ms/myrecoverykey).");
                    std::wstring t = Trim(blOut);
                    if (!t.empty()) OutLine(L"  " + t);
                }
            }
        }
        UiProgress(90, firmware == L"BIOS" ? L"Adding the boot menu entry..." : L"Writing the boot loader...");
        if (firmware == L"BIOS") {
            OutLine(L"Adding the ZanOS entry to the Windows boot menu...");
            CopyOneFile(JoinPath(bootSrc, L"wubildr"), JoinPath(installDrive, L"wubildr"));
            CopyOneFile(JoinPath(bootSrc, L"wubildr.mbr"), JoinPath(installDrive, L"wubildr.mbr"));
            st.rootZubildrWritten = true;
            CopyOneFile(JoinPath(bootSrc, L"wubildr"), JoinPath(JoinPath(installDir, L"winboot"), L"wubildr"));
            CopyOneFile(JoinPath(bootSrc, L"wubildr.mbr"),
                        JoinPath(JoinPath(installDir, L"winboot"), L"wubildr.mbr"));

            std::wstring out = RunBcd({ L"/create", L"/d", bootName, L"/application", L"bootsector" });
            std::wstring guid = ParseBcdGuid(out);
            if (guid.empty()) {
                Fail(L"Could not read the new boot entry ID from bcdedit: " + Trim(out));
            }
            st.createdGuid = guid;
            RunBcd({ L"/set", guid, L"device", L"partition=" + installDrive });
            RunBcd({ L"/set", guid, L"path", L"\\ZanOS\\winboot\\wubildr.mbr" });
            RunBcd({ L"/set", guid, L"description", bootName });
            RunBcd({ L"/displayorder", guid, L"/addfirst" });
            RunBcd({ L"/timeout", L"10" });
            RunBcd({ L"/bootsequence", guid });

            RegSetString(HKEY_LOCAL_MACHINE, regPath, L"BcdGuid", guid);
            RegSetString(HKEY_LOCAL_MACHINE, regPath, L"Firmware", L"BIOS");
            RegSetString(HKEY_LOCAL_MACHINE, regPath, L"InstallDrive", installDrive);
            RegSetString(HKEY_LOCAL_MACHINE, regPath, L"InstallDir", installDir);
            RegSetDword(HKEY_LOCAL_MACHINE, regPath, L"RootZubildr", 1);
        } else {
            OutLine(L"Copying the ZanOS boot loader to the EFI System Partition...");
            std::wstring esp = MountEsp();
            try {
                std::wstring espDir = JoinPath(esp, L"EFI\\ZanOS");
                MakeDirs(espDir);
                st.espWritten = true;
                CopyOneFile(JoinPath(bootSrc, L"shimx64.efi"), JoinPath(espDir, L"shimx64.efi"));
                CopyOneFile(JoinPath(bootSrc, L"mmx64.efi"), JoinPath(espDir, L"mmx64.efi"));
                CopyOneFile(JoinPath(bootSrc, L"grubx64.efi"), JoinPath(espDir, L"grubx64.efi"));
                CopyOneFile(JoinPath(bootSrc, L"MOK.cer"), JoinPath(espDir, L"MOK.cer"));
            } catch (...) {
                DismountEsp(esp);
                throw;
            }
            DismountEsp(esp);
            CopyOneFile(JoinPath(bootSrc, L"shimx64.efi"),
                        JoinPath(JoinPath(installDir, L"winboot"), L"shimx64.efi"));
            CopyOneFile(JoinPath(bootSrc, L"mmx64.efi"),
                        JoinPath(JoinPath(installDir, L"winboot"), L"mmx64.efi"));
            CopyOneFile(JoinPath(bootSrc, L"grubx64.efi"),
                        JoinPath(JoinPath(installDir, L"winboot"), L"grubx64.efi"));
            CopyOneFile(JoinPath(bootSrc, L"MOK.cer"),
                        JoinPath(JoinPath(installDir, L"winboot"), L"MOK.cer"));

            if (GetSecureBootState() == L"On") {
                std::wstring mokWhy;
                if (StageMokEnrollment(bootSrc, mokWhy)) {
                    OutLine(L"Staged the Machine Owner Key for automatic enrollment on the next start.");
                    OutLine(L"When the blue MokManager screen appears, choose Enroll MOK and enter the password: 1");
                } else {
                    OutLine(L"Could not stage the MOK automatically" +
                            (mokWhy.empty() ? L"" : L": " + mokWhy) +
                            L". Enrol it manually on the blue MokManager screen.");
                }
            }

            OutLine(L"Adding the ZanOS entry to the firmware boot menu...");
            std::wstring out = RunBcd({ L"/copy", L"{bootmgr}", L"/d", bootName });
            std::wstring guid = ParseBcdGuid(out);
            if (guid.empty()) {
                Fail(L"Could not read the new boot entry ID from bcdedit: " + Trim(out));
            }
            st.createdGuid = guid;
            RunBcd({ L"/set", guid, L"path", L"\\EFI\\ZanOS\\shimx64.efi" });
            RunBcd({ L"/set", L"{fwbootmgr}", L"displayorder", guid, L"/addfirst" });
            try {
                RunBcd({ L"/set", L"{fwbootmgr}", L"timeout", L"10" });
            } catch (const ZubiError&) {
                OutLine(L"Note: the firmware boot timeout could not be set; the boot menu still works.");
            }
            RunBcd({ L"/set", L"{fwbootmgr}", L"bootsequence", guid });

            RegSetString(HKEY_LOCAL_MACHINE, regPath, L"BcdGuid", guid);
            RegSetString(HKEY_LOCAL_MACHINE, regPath, L"Firmware", L"UEFI");
            RegSetString(HKEY_LOCAL_MACHINE, regPath, L"InstallDrive", installDrive);
            RegSetString(HKEY_LOCAL_MACHINE, regPath, L"InstallDir", installDir);
            RegSetDword(HKEY_LOCAL_MACHINE, regPath, L"RootZubildr", 0);
            RegSetString(HKEY_LOCAL_MACHINE, regPath, L"EspDir", L"\\EFI\\ZanOS");
        }

        // Save the install state, so a later run can roll back a partial install.
        WriteTextUtf8(JoinPath(installDir, L"install.state"),
                      L"guid=" + st.createdGuid + L"\nfirmware=" + firmware + L"\n");

        // Add or update the Uninstall entry in Settings > Apps.
        const wchar_t* uninstKey = L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\ZanOS-Zubi";
        RegSetString(HKEY_LOCAL_MACHINE, uninstKey, L"DisplayName", L"ZanOS 1.3 (inside Windows)");
        RegSetString(HKEY_LOCAL_MACHINE, uninstKey, L"DisplayVersion", L"1.3");
        RegSetString(HKEY_LOCAL_MACHINE, uninstKey, L"Publisher", L"ZanOS");
        RegSetString(HKEY_LOCAL_MACHINE, uninstKey, L"InstallLocation", installDir);
        RegSetString(HKEY_LOCAL_MACHINE, uninstKey, L"UninstallString",
                     QuoteArg(JoinPath(installDir, L"Uninstall-ZanOS.exe")));
        RegSetDword(HKEY_LOCAL_MACHINE, uninstKey, L"NoModify", 1);
        RegSetDword(HKEY_LOCAL_MACHINE, uninstKey, L"NoRepair", 1);

        UiProgress(100, L"Done.");
        WriteTextUtf8(JoinPath(installDir, L"install.complete"), L"ok\n");
        if (!dry) WriteDiagnostics(installDrive, L"Install finished.");
        OutLine();
        OutLine(L"ZanOS is ready for its first start.");
        OutLine(L"  Files: " + installDir);
        OutLine(L"  The first ZanOS start copies the system into " + installDrive +
                L"\\ZanOS\\disks\\root.disk.");
        OutLine(L"  This takes several minutes. Keep the computer on until the desktop or login window shows.");
        OutLine();
        if (firmware == L"UEFI") {
            OutLine(L"To start ZanOS again later, open the boot menu of the computer (often F12, F11 or Esc)");
            OutLine(L"and pick \"ZanOS 1.3\". Windows Boot Manager stays the normal start.");
        } else {
            OutLine(L"To start ZanOS again later, pick \"ZanOS 1.3\" in the Windows boot menu.");
        }
        OutLine();
        if (o.noReboot) {
            OutLine(L"Restart the computer yourself to finish the install.");
        } else {
            OutLine(L"The computer will restart in 15 seconds to finish the install.");
            RebootComputer();
        }
    } catch (const ZubiError& e) {
        exitCode = 1;
        OutLine();
        OutLine(L"ERROR: " + e.msg);
        if (!dry && DirExists(installDirUsed) &&
            !FileExists(JoinPath(installDirUsed, L"install.complete"))) {
            RollbackInstall(st, installDriveUsed, installDirUsed);
        } else if (!dry) {
            OutLine(L"Nothing was changed.");
        }
    } catch (const std::exception& e) {
        exitCode = 1;
        OutLine();
        OutLine(L"ERROR: " + BytesToWide(e.what()));
        if (!dry && DirExists(installDirUsed) &&
            !FileExists(JoinPath(installDirUsed, L"install.complete"))) {
            RollbackInstall(st, installDriveUsed, installDirUsed);
        }
        if (!dry && !g_wizardMode) ReadLine(L"Press Enter to close");
    }
    Wipe(password);
    return exitCode;
}

// ------------------------------------------------------------
//  UNINSTALLER
// ------------------------------------------------------------

static void ShowUninstallHelp()
{
    OutLine(L"Uninstall ZanOS from Windows");
    OutLine(L"");
    OutLine(L"  Uninstall-ZanOS.exe [options]");
    OutLine(L"    --force     Do not ask to type YES.");
    OutLine(L"    --dry-run   Show the steps; remove nothing.");
    OutLine(L"    --selftest  Test the program itself; remove nothing.");
    OutLine(L"    --help      Show this text.");
}

static bool ParseUninstallArgs(int argc, wchar_t** argv, Options& o)
{
    for (int i = 1; i < argc; ++i) {
        std::wstring a = argv[i];
        if (IEquals(a, L"--force")) {
            o.force = true;
        } else if (IEquals(a, L"--dry-run")) {
            o.dryRun = true;
        } else if (IEquals(a, L"--selftest")) {
            o.selfTest = true;
        } else if (IEquals(a, L"--relocated")) {
            o.relocated = true;
        } else if (IEquals(a, L"--help") || IEquals(a, L"-h")) {
            o.help = true;
        } else {
            Fail(L"Unknown option: " + a + L"\nUse --help for the options.");
        }
    }
    return true;
}

static void RemoveBcdEntry(const std::wstring& guid)
{
    if (guid.empty()) return;
    ProcResult r = RunCapture(BcdExe(), JoinArgs({ L"/delete", guid, L"/f" }));
    if (r.exitCode != 0) {
        std::wstring lo = Lower(r.output);
        if (lo.find(L"not found") != std::wstring::npos ||
            lo.find(L"does not exist") != std::wstring::npos ||
            lo.find(L"cannot find") != std::wstring::npos ||
            lo.find(L"not exist") != std::wstring::npos) {
            return;
        }
        OutLine(L"Warning: bcdedit could not remove " + guid + L": " + Trim(r.output));
    }
}

static int RunSelfTestUninstall()
{
    g_selfTestFails = 0;
    Check(NormalizeDriveLetter(L"c:") == L"C:", "normalize c:");
    Check(NormalizeDriveLetter(L"D:\\") == L"D:", "normalize D:\\");
    Check(DriveThrows(L"not a drive"), "reject invalid drive");
    Check(QuoteArg(L"C:\\ZanOS\\Uninstall-ZanOS.exe") == L"\"C:\\ZanOS\\Uninstall-ZanOS.exe\"",
          "quote uninstall path");
    if (g_selfTestFails > 0) {
        OutLine(L"Self-test failed: " + std::to_wstring(g_selfTestFails) + L" check(s).");
        return 1;
    }
    OutLine(L"Self-test OK.");
    return 0;
}

// When the uninstaller runs from inside C:\ZanOS (for example from Settings >
// Apps), it cannot delete its own folder. Copy it to the temp folder, start
// the copy and exit so the copy can remove the whole folder.
static bool RelocateIfInsideInstallDir(const std::wstring& installDir, const Options& o)
{
    if (o.relocated || installDir.empty()) return false;
    std::wstring self = GetModulePath();
    if (!PathIsInside(self, installDir)) return false;

    wchar_t tmp[MAX_PATH + 1];
    DWORD n = GetTempPathW(MAX_PATH, tmp);
    if (n == 0 || n > MAX_PATH) return false;
    std::wstring dest = JoinPath(std::wstring(tmp, n), L"ZanOS-Zubi-Uninstall.exe");
    DeleteFileW(FsPath(dest).c_str());
    if (!CopyFileW(FsPath(self).c_str(), FsPath(dest).c_str(), FALSE)) {
        Fail(L"Could not copy the uninstaller to the temp folder: " + LastErr());
    }

    std::wstring params = QuoteWinArg(dest) + L" --relocated";
    if (o.force) params += L" --force";
    std::vector<wchar_t> cmd(params.begin(), params.end());
    cmd.push_back(L'\0');
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(dest.c_str(), cmd.data(), nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si, &pi)) {
        DWORD e = GetLastError();
        Fail(L"Could not start the uninstaller copy: " + Win32Err(e));
    }
    WaitForSingleObject(pi.hProcess, 0);
    CloseHandle(pi.hThread);
    CloseHandle(pi.hProcess);
    return true;
}

// Remove every firmware boot entry that points at the ZanOS loader. This also
// removes stale copies that an older install left behind.
static void RemoveZanOSFirmwareEntries()
{
    ProcResult r = RunCapture(BcdExe(), L"/enum firmware");
    if (r.exitCode != 0) return;
    std::vector<std::wstring> ids;
    std::wstring blockId;
    bool blockZanOS = false;
    auto flush = [&]() {
        if (!blockId.empty() && blockZanOS) ids.push_back(blockId);
        blockId.clear();
        blockZanOS = false;
    };
    size_t pos = 0;
    while (pos <= r.output.size()) {
        size_t nl = r.output.find(L'\n', pos);
        std::wstring line = r.output.substr(pos, nl == std::wstring::npos ? std::wstring::npos : nl - pos);
        pos = (nl == std::wstring::npos) ? r.output.size() + 1 : nl + 1;
        line = Trim(line);
        if (line.empty()) {
            flush();
            continue;
        }
        std::wstring s = Lower(line);
        if (s.rfind(L"identifier", 0) == 0) {
            size_t b = line.find(L'{');
            if (b != std::wstring::npos) blockId = line.substr(b);
        } else if (s.rfind(L"description", 0) == 0) {
            size_t b = line.find_first_of(L" \t");
            if (b != std::wstring::npos && Trim(line.substr(b)).find(L"ZanOS") != std::wstring::npos) blockZanOS = true;
        } else if (s.rfind(L"path", 0) == 0 &&
                   (s.find(L"\\efi\\zanos\\") != std::wstring::npos ||
                    s.find(L"\\zanos\\winboot\\") != std::wstring::npos)) {
            blockZanOS = true;
        }
    }
    flush();
    for (const auto& id : ids) {
        if (IEquals(id, L"{bootmgr}") || IEquals(id, L"{fwbootmgr}")) continue;
        RunCapture(BcdExe(), L"/set {fwbootmgr} displayorder " + id + L" /remove");
        ProcResult del = RunCapture(BcdExe(), L"/delete " + id + L" /f");
        if (del.exitCode == 0) OutLine(L"Removed extra boot entry " + id + L".");
    }
    // Put the firmware boot menu back to its default state.
    RunCapture(BcdExe(), L"/deletevalue {fwbootmgr} timeout");
}

static int RunUninstaller(int argc, wchar_t** argv)
{
    Options o;
    ParseUninstallArgs(argc, argv, o);
    if (g_wizardMode) {
        o.force = true;
        o.dryRun = false;
        o.relocated = o.relocated || g_wizardOptions.relocated;
    }
    if (o.help) {
        ShowUninstallHelp();
        return 0;
    }
    if (o.selfTest) return RunSelfTestUninstall();

    if (!o.dryRun && !IsAdmin()) {
        Elevate(argc, argv);
        return 0;
    }

    int exitCode = 0;
    try {
        OutLine();
        OutLine(L"Uninstall ZanOS from Windows");
        OutLine(L"=============================");
        OutLine();

        const wchar_t* regPath = L"SOFTWARE\\ZanOS\\Zubi";
        std::wstring bcdGuid, firmware, installDrive = L"C:", installDir = L"C:\\ZanOS",
                                    espDir = L"\\EFI\\ZanOS";
        bool rootZubildr = false;
        if (RegKeyExists(HKEY_LOCAL_MACHINE, regPath)) {
            RegGetString(HKEY_LOCAL_MACHINE, regPath, L"BcdGuid", bcdGuid);
            RegGetString(HKEY_LOCAL_MACHINE, regPath, L"Firmware", firmware);
            std::wstring s;
            if (RegGetString(HKEY_LOCAL_MACHINE, regPath, L"InstallDrive", s)) {
                installDrive = NormalizeDriveLetter(s);
            }
            if (RegGetString(HKEY_LOCAL_MACHINE, regPath, L"InstallDir", s)) installDir = s;
            DWORD d = 0;
            if (RegGetDword(HKEY_LOCAL_MACHINE, regPath, L"RootZubildr", d)) rootZubildr = (d != 0);
            if (RegGetString(HKEY_LOCAL_MACHINE, regPath, L"EspDir", s)) espDir = s;
        } else {
            OutLine(L"The ZanOS install record was not found in the registry. Looking for known files, boot entries and EFI files only.");
            if (!PathExists(installDir) && FindZanOSBcdGuids().empty()) {
                Fail(L"ZanOS was not found on this computer.");
            }
            firmware = GetFirmwareType();
        }
        if (firmware.empty()) firmware = L"Unknown";

        if (!o.dryRun && RelocateIfInsideInstallDir(installDir, o)) {
            return 0;
        }

        OutLine(L"ZanOS folder: " + installDir);
        if (!bcdGuid.empty()) {
            OutLine(L"Boot entry: " + bcdGuid);
        } else {
            OutLine(L"Boot entry: none recorded");
        }
        if (firmware == L"UEFI") OutLine(L"EFI files: \\EFI\\ZanOS on the EFI System Partition");
        if (rootZubildr) {
            OutLine(L"BIOS loader: " + installDrive + L"\\wubildr and " + installDrive + L"\\wubildr.mbr");
        }
        OutLine();
        OutLine(L"This deletes the ZanOS system, its home folder and all files in it.");
        OutLine(L"Windows and your other files are not changed.");

        if (o.dryRun) {
            OutLine();
            OutLine(L"[DryRun] No changes will be made.");
            if (!bcdGuid.empty()) OutLine(L"[DryRun] Would remove the boot entry " + bcdGuid + L".");
            if (firmware == L"UEFI") {
                OutLine(L"[DryRun] Would remove the EFI folder \\EFI\\ZanOS from the EFI System Partition.");
            }
            if (rootZubildr) {
                OutLine(L"[DryRun] Would remove " + installDrive + L"\\wubildr and " + installDrive +
                        L"\\wubildr.mbr.");
            }
            if (PathExists(installDir)) {
                OutLine(L"[DryRun] Would remove the folder " + installDir + L" and all its files.");
            }
            OutLine(L"[DryRun] Would remove the ZanOS registry settings and the Apps uninstall entry.");
            OutLine(L"[DryRun] Check finished. Nothing was removed.");
            return 0;
        }

        if (!o.force) {
            std::wstring answer = ReadLine(L"Type YES to remove ZanOS: ");
            if (answer != L"YES") {
                OutLine(L"Canceled. Nothing was removed.");
                return 0;
            }
        }
        OutLine();

        UiProgress(-1, L"Removing ZanOS...");
        if (!bcdGuid.empty()) {
            OutLine(L"Removing the boot entry...");
            RemoveBcdEntry(bcdGuid);
        }
        // Remove every ZanOS boot entry in the Windows and firmware menus,
        // also old "ZanOS 1.1" and "ZanOS 1.2" entries and entries without a
        // saved GUID.
        for (const auto& g : FindZanOSBcdGuids()) {
            if (IEquals(g, bcdGuid)) continue;
            OutLine(L"Removing the boot entry " + g + L"...");
            RemoveBcdEntry(g);
        }
        RemoveZanOSFirmwareEntries();
        {
            OutLine(L"Removing the EFI boot loader...");
            std::wstring esp;
            try {
                esp = MountEsp();
                try {
                    std::wstring rel = TrimLeftChars(espDir, L"\\/");
                    std::wstring full = JoinPath(esp, rel);
                    if (PathExists(full)) DeleteTree(full);
                    std::wstring plain = JoinPath(esp, L"EFI\\ZanOS");
                    if (!IEquals(full, plain) && PathExists(plain)) DeleteTree(plain);
                } catch (...) {
                    DismountEsp(esp);
                    throw;
                }
                DismountEsp(esp);
            } catch (const ZubiError& e) {
                if (!esp.empty()) DismountEsp(esp);
                if (e.msg.find(L"Could not find the EFI System Partition") == std::wstring::npos) {
                    OutLine(L"Warning: could not remove the EFI folder: " + e.msg);
                }
            }
        }
        {
            // Remove old BIOS loader files on the install drive and on C:.
            std::vector<std::wstring> drives{ installDrive };
            if (!IEquals(installDrive, L"C:")) drives.push_back(L"C:");
            for (const auto& drv : drives) {
                for (const wchar_t* name : { L"wubildr", L"wubildr.mbr", L"ZanOS.install.lock" }) {
                    std::wstring f = JoinPath(drv, name);
                    if (!PathExists(f)) continue;
                    DWORD attr = AttributesOf(f);
                    if (attr != INVALID_FILE_ATTRIBUTES &&
                        (attr & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN | FILE_ATTRIBUTE_SYSTEM)) != 0) {
                        SetFileAttributesW(FsPath(f).c_str(), FILE_ATTRIBUTE_NORMAL);
                    }
                    if (!DeleteFileW(FsPath(f).c_str())) {
                        OutLine(L"Warning: could not remove " + f + L": " + LastErr());
                        exitCode = 1;
                    }
                }
            }
        }
        if (PathExists(installDir)) {
            OutLine(L"Removing " + installDir + L" (this can take a minute)...");
            // Remove every file first. The uninstaller copy in the folder is
            // not running (the running copy is in the temp folder).
            try {
                DeleteTree(installDir);
            } catch (const ZubiError& e) {
                // Do not leave the registry or boot entries behind when one
                // file is locked. Report the file and the rest still goes.
                OutLine(L"Warning: " + e.msg);
                OutLine(L"Close ZanOS, Explorer windows and other programs that use the folder, then run the uninstaller again.");
                exitCode = 1;
            }
        }
        // Old logs and diagnostics.
        wchar_t progData[32768];
        DWORD pdN = GetEnvironmentVariableW(L"ProgramData", progData, 32768);
        std::wstring pd = (pdN > 0 && pdN < 32768) ? std::wstring(progData, pdN) : L"C:\\ProgramData";
        TryDeleteTree(JoinPath(pd, L"ZanOS"));
        // Old registry records, including the 32-bit Uninstall key.
        RegDeleteTreeIfExists(HKEY_LOCAL_MACHINE, regPath);
        RegDeleteTreeIfExists(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ZanOS");
        RegDeleteTreeIfExists(HKEY_LOCAL_MACHINE,
                              L"SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\ZanOS-Zubi");
        RegDeleteTreeIfExists(HKEY_LOCAL_MACHINE,
                              L"SOFTWARE\\WOW6432Node\\Microsoft\\Windows\\CurrentVersion\\Uninstall\\ZanOS-Zubi");
        OutLine();
        OutLine(L"ZanOS was removed. Windows starts as before.");
        if (o.relocated) {
            // The temp copy cannot delete itself now; remove it at the next start.
            MoveFileExW(FsPath(GetModulePath()).c_str(), nullptr, MOVEFILE_DELAY_UNTIL_REBOOT);
        }
        UiProgress(100, L"Done.");
    } catch (const ZubiError& e) {
        exitCode = 1;
        OutLine();
        OutLine(L"ERROR: " + e.msg);
    } catch (const std::exception& e) {
        exitCode = 1;
        OutLine();
        OutLine(L"ERROR: " + BytesToWide(e.what()));
    }
    return exitCode;
}

struct ZubiWorkerArgs {
    int argc;
    wchar_t** argv;
    int rc;
};

static ZubiWorkerArgs g_workerArgs{ 0, nullptr, 0 };

static DWORD WINAPI ZubiWorkerProc(LPVOID p)
{
    ZubiWorkerArgs* a = (ZubiWorkerArgs*)p;
    if (g_isUninstall) {
        a->rc = RunUninstaller(a->argc, a->argv);
    } else {
        a->rc = RunInstaller(a->argc, a->argv);
    }
    // The window belongs to the UI thread. Hand the result back to it.
    if (g_hwndMain) PostMessageW(g_hwndMain, WM_ZUBI_DONE, (WPARAM)a->rc, 0);
    return 0;
}

static bool HasArg(int argc, wchar_t** argv, const wchar_t* name)
{
    for (int i = 1; i < argc; ++i) {
        if (IEquals(argv[i], name)) return true;
    }
    return false;
}

static bool RunDirect(int argc, wchar_t** argv)
{
    return HasArg(argc, argv, L"--selftest") || HasArg(argc, argv, L"--diagnose") ||
           HasArg(argc, argv, L"--help") || HasArg(argc, argv, L"-h");
}

static bool DetectUninstallMode(int argc, wchar_t** argv)
{
    if (HasArg(argc, argv, L"--uninstall") || HasArg(argc, argv, L"-u")) return true;
    std::wstring low = Lower(GetModulePath());
    return low.find(L"uninstall") != std::wstring::npos;
}

static bool DetectResizeMode(int argc, wchar_t** argv)
{
    if (HasArg(argc, argv, L"--resize") || HasArg(argc, argv, L"-r")) return true;
    std::wstring low = Lower(GetModulePath());
    return low.find(L"resize") != std::wstring::npos;
}

// ------------------------------------------------------------
//  Modern setup wizard
// ------------------------------------------------------------
enum {
    PG_WELCOME = 0, PG_ACCOUNT, PG_SIZE, PG_SOURCE, PG_PROGRESS, PG_FINISH,
    PG_UCONFIRM, PG_UPROGRESS, PG_UFINISH, PG_COUNT
};

#define IDC_BACK 301
#define IDC_NEXT 302
#define IDC_CLOSE 303
#define IDC_BROWSE 304
#define IDC_RESTART 305
#define IDC_ERROR 306
#define ID_ED_USER 401
#define ID_ED_FULL 402
#define ID_ED_PC 403
#define ID_ED_PW 404
#define ID_ED_PW2 405
#define ID_ED_SIZE 406
#define ID_RESIZE_ED 501
#define ID_RESIZE_BTN 502
#define ID_RESIZE_CANCEL 503

static const int WIZ_W = 720;
static const int WIZ_H = 500;

static int g_page = PG_WELCOME;
static HWND g_pageCtl[PG_COUNT][16];
static int g_pageCtlN[PG_COUNT];
static HWND g_statusCtl = nullptr;
static HWND g_progressCtl = nullptr;
static HWND g_errCtl = nullptr;
static HWND g_edUser = nullptr, g_edFull = nullptr, g_edPc = nullptr, g_edPw = nullptr, g_edPw2 = nullptr;
static HWND g_edSize = nullptr, g_sizeInfo = nullptr;
static HWND g_sourceInfo = nullptr;
static HWND g_uinfo = nullptr;
static HWND g_btnBack = nullptr, g_btnNext = nullptr, g_btnClose = nullptr, g_btnRestart = nullptr;
static HFONT g_font = nullptr, g_fontBold = nullptr, g_fontH1 = nullptr;
static std::wstring g_pageTitle;
static int g_finishRc = 0;
static bool g_uCanRemove = true;

static HWND AddCtl(int page, const wchar_t* cls, const wchar_t* text, DWORD style, int x, int y, int w, int h,
                   int id, HFONT font, DWORD exStyle = 0)
{
    HWND c = CreateWindowExW(exStyle, cls, text, WS_CHILD | style, x, y, w, h, g_hwndMain,
                             (HMENU)(INT_PTR)id, g_hInstance, nullptr);
    if (c) {
        if (font) SendMessageW(c, WM_SETFONT, (WPARAM)font, TRUE);
        if (page >= 0 && page < PG_COUNT && g_pageCtlN[page] < 16) g_pageCtl[page][g_pageCtlN[page]++] = c;
    }
    return c;
}

static std::wstring CtrlText(HWND h)
{
    wchar_t buf[2048] = L"";
    if (h) GetWindowTextW(h, buf, 2048);
    return buf;
}

static void RefreshSourceInfo()
{
    std::wstring exeDir = GetExeDir();
    if (!g_wizardOptions.isoPath.empty()) {
        // An ISO picked by the user or by --iso wins over a disc.
        g_wizardOptions.fromDisc = false;
        g_wizardOptions.discRoot.clear();
    } else {
        std::wstring dr;
        if (FindZanOSDisc(exeDir, dr)) {
            g_wizardOptions.fromDisc = true;
            g_wizardOptions.discRoot = dr;
        } else {
            g_wizardOptions.fromDisc = false;
            g_wizardOptions.discRoot.clear();
            std::wstring found = FindIsoFile(exeDir);
            if (!found.empty()) g_wizardOptions.isoPath = found;
        }
    }
    std::wstring info;
    if (g_wizardOptions.fromDisc) {
        info = L"ZanOS disc found:\n" + g_wizardOptions.discRoot;
    } else if (!g_wizardOptions.isoPath.empty() && FileExists(g_wizardOptions.isoPath)) {
        info = L"ZanOS ISO file:\n" + g_wizardOptions.isoPath;
    } else if (!g_wizardOptions.isoPath.empty()) {
        info = L"The file was not found:\n" + g_wizardOptions.isoPath;
    } else {
        info = L"No ZanOS disc or ISO file was found.\n\nPut the ZanOS ISO file in the installer folder or Downloads,\nor click \"Browse for ISO\" to pick it.";
    }
    if (g_sourceInfo) SetWindowTextW(g_sourceInfo, info.c_str());
}

static void RefreshSizeInfo()
{
    DriveInfo di = GetDriveInfo(L"C:");
    wchar_t buf[256];
    swprintf(buf, 256,
             L"Free space on C: %.1f GB.\nZanOS needs the chosen disk size plus 1 GB free. 24 GB is good for most PCs.",
             (double)di.freeBytes / (1024.0 * 1024.0 * 1024.0));
    if (g_sizeInfo) SetWindowTextW(g_sizeInfo, buf);
}

static void RefreshUninstallInfo()
{
    const wchar_t* regPath = L"SOFTWARE\\ZanOS\\Zubi";
    std::wstring bcdGuid, firmware, installDir = L"C:\\ZanOS", s;
    if (RegKeyExists(HKEY_LOCAL_MACHINE, regPath)) {
        RegGetString(HKEY_LOCAL_MACHINE, regPath, L"BcdGuid", bcdGuid);
        RegGetString(HKEY_LOCAL_MACHINE, regPath, L"Firmware", firmware);
        if (RegGetString(HKEY_LOCAL_MACHINE, regPath, L"InstallDir", s)) installDir = s;
    }
    bool found = RegKeyExists(HKEY_LOCAL_MACHINE, regPath) || PathExists(L"C:\\ZanOS");
    std::wstring info;
    if (!found) {
        g_uCanRemove = false;
        info = L"ZanOS was not found on this computer.\n\nNothing can be removed.";
    } else {
        g_uCanRemove = true;
        info = L"ZanOS folder:\n" + installDir + L"\n";
        if (!bcdGuid.empty()) info += L"\nBoot entry: " + bcdGuid + L"\n";
        if (firmware == L"UEFI") info += L"\nEFI files: \\EFI\\ZanOS on the EFI System Partition\n";
        info += L"\nThis removes ZanOS and all files in it.\nWindows and your other files are not changed.";
    }
    if (g_uinfo) SetWindowTextW(g_uinfo, info.c_str());
}

static void ShowPage(int page)
{
    g_page = page;
    for (int p = 0; p < PG_COUNT; ++p) {
        for (int i = 0; i < g_pageCtlN[p]; ++i) ShowWindow(g_pageCtl[p][i], SW_HIDE);
    }
    for (int i = 0; i < g_pageCtlN[page]; ++i) ShowWindow(g_pageCtl[page][i], SW_SHOW);

    bool back = false, next = false, close = true, restart = false;
    std::wstring nextText = L"Next", closeText = L"Cancel";
    switch (page) {
    case PG_WELCOME: g_pageTitle = L"Setup"; next = true; closeText = L"Cancel"; break;
    case PG_ACCOUNT: g_pageTitle = L"Account"; back = true; next = true; closeText = L"Cancel"; break;
    case PG_SIZE: g_pageTitle = L"Disk size"; back = true; next = true; closeText = L"Cancel"; break;
    case PG_SOURCE: g_pageTitle = L"ZanOS files"; back = true; next = true; nextText = L"Install"; closeText = L"Cancel"; break;
    case PG_PROGRESS: g_pageTitle = L"Installing ZanOS"; close = false; break;
    case PG_FINISH:
        g_pageTitle = g_finishRc == 0 ? L"Install complete" : L"Install stopped";
        closeText = L"Close";
        restart = (g_finishRc == 0 && !g_wizardOptions.noReboot);
        break;
    case PG_UCONFIRM: g_pageTitle = L"Remove ZanOS"; next = true; nextText = L"Remove"; closeText = L"Cancel"; break;
    case PG_UPROGRESS: g_pageTitle = L"Removing ZanOS"; close = false; break;
    case PG_UFINISH:
        g_pageTitle = g_finishRc == 0 ? L"Uninstall complete" : L"Uninstall stopped";
        closeText = L"Close";
        break;
    }

    ShowWindow(g_btnBack, back ? SW_SHOW : SW_HIDE);
    ShowWindow(g_btnNext, next ? SW_SHOW : SW_HIDE);
    ShowWindow(g_btnClose, close ? SW_SHOW : SW_HIDE);
    ShowWindow(g_btnRestart, restart ? SW_SHOW : SW_HIDE);
    EnableWindow(g_btnNext, !(page == PG_UCONFIRM && !g_uCanRemove));
    SetWindowTextW(g_btnNext, nextText.c_str());
    SetWindowTextW(g_btnClose, closeText.c_str());
    MoveWindow(g_btnNext, close ? 484 : 600, 448, 104, 34, TRUE);

    bool showErr = (page == PG_ACCOUNT || page == PG_SOURCE);
    if (showErr) {
        SetWindowTextW(g_errCtl, L"");
        MoveWindow(g_errCtl, 32, page == PG_ACCOUNT ? 372 : 352, 656, 24, TRUE);
        ShowWindow(g_errCtl, SW_SHOW);
    } else {
        ShowWindow(g_errCtl, SW_HIDE);
    }

    bool showProgress = (page == PG_PROGRESS || page == PG_UPROGRESS);
    bool showFinish = (page == PG_FINISH || page == PG_UFINISH);
    ShowWindow(g_statusCtl, showProgress ? SW_SHOW : SW_HIDE);
    ShowWindow(g_progressCtl, showProgress ? SW_SHOW : SW_HIDE);
    if (g_hwndLog) {
        if (showProgress) {
            MoveWindow(g_hwndLog, 32, 180, 656, 240, TRUE);
            ShowWindow(g_hwndLog, SW_SHOW);
        } else if (showFinish) {
            MoveWindow(g_hwndLog, 32, 280, 656, 140, TRUE);
            ShowWindow(g_hwndLog, SW_SHOW);
        } else {
            ShowWindow(g_hwndLog, SW_HIDE);
        }
    }

    if (page == PG_SIZE) RefreshSizeInfo();
    if (page == PG_SOURCE) RefreshSourceInfo();
    InvalidateRect(g_hwndMain, nullptr, TRUE);
}

static void StartWorker(bool uninstall)
{
    g_wizardMode = true;
    g_wizardIsUninstall = uninstall;
    g_isUninstall = uninstall;
    g_finishRc = 0;
    if (g_hwndLog) SetWindowTextW(g_hwndLog, L"");
    SetWindowTextW(g_statusCtl, L"Starting...");
    SendMessageW(g_progressCtl, PBM_SETMARQUEE, FALSE, 0);
    SendMessageW(g_progressCtl, PBM_SETPOS, 0, 0);
    ShowPage(uninstall ? PG_UPROGRESS : PG_PROGRESS);
    g_workerRunning = true;
    g_workerArgs.argc = 0;
    g_workerArgs.argv = nullptr;
    g_workerArgs.rc = 0;
    HANDLE hThread = CreateThread(nullptr, 0, ZubiWorkerProc, &g_workerArgs, 0, nullptr);
    if (!hThread) {
        g_workerRunning = false;
        g_finishRc = 1;
        OutLine(L"ERROR: Could not start the work.");
        ShowPage(uninstall ? PG_UFINISH : PG_FINISH);
        return;
    }
    CloseHandle(hThread);
}

static LRESULT CALLBACK ZubiWizardProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE: {
        g_hwndMain = hwnd;
        g_font = CreateFontW(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                             CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        g_fontBold = CreateFontW(-17, 0, 0, 0, FW_SEMIBOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                 CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        g_fontH1 = CreateFontW(-27, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                               CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

        const wchar_t* welcome =
            L"Zubi installs ZanOS next to Windows.\n\n"
            L"  \x2022  The ZanOS files go to C:\\ZanOS on this PC.\n"
            L"  \x2022  Windows and your other files stay as they are.\n"
            L"  \x2022  ZanOS starts from the Windows boot menu.\n"
            L"  \x2022  You can remove ZanOS at any time with the uninstaller.\n\n"
            L"Click Next to continue.";
        AddCtl(PG_WELCOME, L"STATIC", L"Install ZanOS 1.3 inside Windows", SS_LEFT, 32, 104, 656, 40, -1, g_fontH1);
        AddCtl(PG_WELCOME, L"STATIC", welcome, SS_LEFT, 32, 160, 656, 230, -1, g_font);

        // Account page.
        AddCtl(PG_ACCOUNT, L"STATIC", L"Choose the account and name for ZanOS.", SS_LEFT, 32, 104, 656, 28, -1, g_fontBold);
        const wchar_t* labels[5] = { L"User name", L"Full name", L"Computer name", L"Password", L"Confirm password" };
        for (int i = 0; i < 5; ++i) {
            AddCtl(PG_ACCOUNT, L"STATIC", labels[i], SS_LEFT, 32, 151 + i * 42, 170, 22, -1, g_font);
        }
        std::wstring defUser = g_wizardOptions.userName.empty() ? DefaultUserName() : g_wizardOptions.userName;
        std::wstring defPc = g_wizardOptions.computerName.empty() ? L"zanos-pc" : g_wizardOptions.computerName;
        DWORD es = WS_TABSTOP | ES_AUTOHSCROLL;
        g_edUser = AddCtl(PG_ACCOUNT, L"EDIT", defUser.c_str(), es, 212, 146, 320, 26, ID_ED_USER, g_font, WS_EX_CLIENTEDGE);
        g_edFull = AddCtl(PG_ACCOUNT, L"EDIT", g_wizardOptions.fullName.c_str(), es, 212, 188, 320, 26, ID_ED_FULL, g_font, WS_EX_CLIENTEDGE);
        g_edPc = AddCtl(PG_ACCOUNT, L"EDIT", defPc.c_str(), es, 212, 230, 320, 26, ID_ED_PC, g_font, WS_EX_CLIENTEDGE);
        g_edPw = AddCtl(PG_ACCOUNT, L"EDIT", L"", es | ES_PASSWORD, 212, 272, 320, 26, ID_ED_PW, g_font, WS_EX_CLIENTEDGE);
        g_edPw2 = AddCtl(PG_ACCOUNT, L"EDIT", L"", es | ES_PASSWORD, 212, 314, 320, 26, ID_ED_PW2, g_font, WS_EX_CLIENTEDGE);
        AddCtl(PG_ACCOUNT, L"STATIC", L"Lowercase letters, numbers, - and _; start with a letter.", SS_LEFT, 212, 344, 440, 20, -1, g_font);

        // Size page.
        AddCtl(PG_SIZE, L"STATIC", L"Choose the size of the ZanOS disk file.", SS_LEFT, 32, 104, 656, 28, -1, g_fontBold);
        g_sizeInfo = AddCtl(PG_SIZE, L"STATIC", L"", SS_LEFT, 32, 146, 656, 60, -1, g_font);
        AddCtl(PG_SIZE, L"STATIC", L"Disk size in GB", SS_LEFT, 32, 226, 170, 22, -1, g_font);
        std::wstring sizeDefault = std::to_wstring(g_wizardOptions.sizeGB < 20 ? 24 : g_wizardOptions.sizeGB);
        g_edSize = AddCtl(PG_SIZE, L"EDIT", sizeDefault.c_str(), WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL, 212, 222, 120, 26, ID_ED_SIZE, g_font, WS_EX_CLIENTEDGE);
        AddCtl(PG_SIZE, L"STATIC", L"ZanOS uses this space for its own disk. 20 GB is the minimum; larger sizes need enough free space on C:.", SS_LEFT, 32, 280, 656, 22, -1, g_font);

        // Source page.
        AddCtl(PG_SOURCE, L"STATIC", L"Zubi uses the ZanOS disc first, then a ZanOS ISO file.", SS_LEFT, 32, 104, 656, 24, -1, g_fontBold);
        g_sourceInfo = AddCtl(PG_SOURCE, L"STATIC", L"", SS_LEFT, 32, 140, 656, 150, -1, g_font);
        AddCtl(PG_SOURCE, L"BUTTON", L"Browse for ISO...", WS_TABSTOP, 32, 300, 150, 32, IDC_BROWSE, g_font);

        // Confirm uninstall page.
        AddCtl(PG_UCONFIRM, L"STATIC", L"Remove ZanOS from this computer?", SS_LEFT, 32, 104, 656, 30, -1, g_fontBold);
        g_uinfo = AddCtl(PG_UCONFIRM, L"STATIC", L"", SS_LEFT, 32, 148, 656, 240, -1, g_font);

        // Finish pages.
        AddCtl(PG_FINISH, L"STATIC", L"", SS_LEFT, 32, 110, 656, 150, -1, g_fontBold);
        AddCtl(PG_UFINISH, L"STATIC", L"", SS_LEFT, 32, 110, 656, 150, -1, g_fontBold);

        g_statusCtl = AddCtl(-1, L"STATIC", L"", SS_LEFT, 32, 108, 656, 24, -1, g_fontBold);
        g_progressCtl = CreateWindowExW(0, PROGRESS_CLASSW, L"", WS_CHILD, 32, 146, 656, 18, hwnd,
                                        (HMENU)(INT_PTR)407, g_hInstance, nullptr);
        SendMessageW(g_progressCtl, PBM_SETRANGE, 0, MAKELPARAM(0, 100));
        SendMessageW(g_progressCtl, PBM_SETPOS, 0, 0);
        g_hwndLog = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                    WS_CHILD | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY | WS_VSCROLL | ES_WANTRETURN,
                                    32, 180, 656, 240, hwnd, (HMENU)(INT_PTR)410, g_hInstance, nullptr);
        SendMessageW(g_hwndLog, WM_SETFONT, (WPARAM)g_font, TRUE);

        g_errCtl = AddCtl(-1, L"STATIC", L"", SS_LEFT, 32, 352, 656, 24, IDC_ERROR, g_font);

        g_btnBack = AddCtl(-1, L"BUTTON", L"Back", WS_TABSTOP, 384, 448, 92, 34, IDC_BACK, g_font);
        g_btnNext = AddCtl(-1, L"BUTTON", L"Next", WS_TABSTOP | BS_DEFPUSHBUTTON, 484, 448, 104, 34, IDC_NEXT, g_font);
        g_btnClose = AddCtl(-1, L"BUTTON", L"Cancel", WS_TABSTOP, 600, 448, 100, 34, IDC_CLOSE, g_font);
        g_btnRestart = AddCtl(-1, L"BUTTON", L"Restart now", WS_TABSTOP, 462, 448, 130, 34, IDC_RESTART, g_font);

        RefreshUninstallInfo();
        ShowPage(g_isUninstall ? PG_UCONFIRM : PG_WELCOME);
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT hdr = { 0, 0, WIZ_W, 90 };
        FillSolidRect(dc, hdr, RGB(15, 35, 68));
        RECT hdr2 = { 0, 90, WIZ_W, 96 };
        FillSolidRect(dc, hdr2, RGB(0, 153, 204));
        RECT body = { 0, 96, WIZ_W, WIZ_H };
        FillRect(dc, &body, (HBRUSH)GetStockObject(WHITE_BRUSH));
        RECT foot = { 0, 428, WIZ_W, WIZ_H };
        FillSolidRect(dc, foot, RGB(245, 247, 250));
        RECT sep = { 0, 428, WIZ_W, 429 };
        FillSolidRect(dc, sep, RGB(210, 218, 230));
        // Draw the program icon in the header.
        if (g_appIcon) {
            DrawIconEx(dc, 24, 25, g_appIcon, 40, 40, 0, nullptr, DI_NORMAL);
        }
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        HFONT old = (HFONT)SelectObject(dc, g_fontH1 ? g_fontH1 : (HFONT)GetStockObject(DEFAULT_GUI_FONT));
        RECT r = { 74, 16, 690, 52 };
        DrawTextW(dc, L"ZanOS", -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        SelectObject(dc, g_fontBold ? g_fontBold : (HFONT)GetStockObject(DEFAULT_GUI_FONT));
        SetTextColor(dc, RGB(195, 218, 245));
        r = { 74, 54, 690, 84 };
        DrawTextW(dc, g_pageTitle.c_str(), -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        // Small version line in the header corner.
        SelectObject(dc, g_font ? g_font : (HFONT)GetStockObject(DEFAULT_GUI_FONT));
        SetTextColor(dc, RGB(150, 180, 220));
        r = { 580, 62, 700, 84 };
        DrawTextW(dc, L"Version 1.3", -1, &r, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
        SelectObject(dc, old);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wParam;
        HWND c = (HWND)lParam;
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, c == g_errCtl ? RGB(180, 30, 30) : RGB(30, 30, 30));
        return (LRESULT)GetStockObject(WHITE_BRUSH);
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (HIWORD(wParam) == BN_CLICKED || id == IDCANCEL) {
            if (id == IDC_CLOSE || id == IDCANCEL) {
                if (g_workerRunning) return 0;
                DestroyWindow(hwnd);
                return 0;
            }
            if (id == IDC_RESTART) {
                RebootComputer();
                return 0;
            }
            if (id == IDC_BROWSE) {
                wchar_t file[MAX_PATH * 2] = L"";
                OPENFILENAMEW ofn{};
                ofn.lStructSize = sizeof(ofn);
                ofn.hwndOwner = hwnd;
                ofn.lpstrFilter = L"ZanOS ISO (*.iso)\0*.iso\0All files (*.*)\0*.*\0";
                ofn.lpstrFile = file;
                ofn.nMaxFile = MAX_PATH * 2;
                ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
                if (GetOpenFileNameW(&ofn)) {
                    g_wizardOptions.isoPath = file;
                    g_wizardOptions.fromDisc = false;
                    RefreshSourceInfo();
                }
                return 0;
            }
            if (id == IDC_BACK) {
                if (g_page == PG_ACCOUNT) ShowPage(PG_WELCOME);
                else if (g_page == PG_SIZE) ShowPage(PG_ACCOUNT);
                else if (g_page == PG_SOURCE) ShowPage(PG_SIZE);
                return 0;
            }
            if (id == IDC_NEXT || id == IDOK) {
                if (g_workerRunning) return 0;
                switch (g_page) {
                case PG_WELCOME:
                    ShowPage(PG_ACCOUNT);
                    SetFocus(g_edUser);
                    return 0;
                case PG_ACCOUNT: {
                    std::wstring user = Trim(CtrlText(g_edUser));
                    std::wstring full = Trim(CtrlText(g_edFull));
                    std::wstring pc = Trim(CtrlText(g_edPc));
                    std::wstring pw = CtrlText(g_edPw);
                    std::wstring pw2 = CtrlText(g_edPw2);
                    if (!IsValidUserName(user)) {
                        SetWindowTextW(g_errCtl, L"User name: use lowercase letters, numbers, - and _; start with a letter.");
                        return 0;
                    }
                    if (full.empty()) full = user;
                    if (!IsValidHostName(pc)) {
                        SetWindowTextW(g_errCtl, L"Computer name: use letters, numbers and -; start and end with a letter or number.");
                        return 0;
                    }
                    if (pw.empty()) {
                        SetWindowTextW(g_errCtl, L"The password cannot be empty.");
                        return 0;
                    }
                    if (pw.find(L'\r') != std::wstring::npos || pw.find(L'\n') != std::wstring::npos) {
                        SetWindowTextW(g_errCtl, L"The password cannot contain a line break.");
                        return 0;
                    }
                    if (pw != pw2) {
                        SetWindowTextW(g_errCtl, L"The two passwords do not match.");
                        return 0;
                    }
                    g_wizardOptions.userName = user;
                    g_wizardOptions.fullName = full;
                    g_wizardOptions.computerName = pc;
                    g_wizardOptions.password = pw;
                    g_wizardOptions.havePassword = true;
                    ShowPage(PG_SIZE);
                    return 0;
                }
                case PG_SIZE: {
                    std::wstring sz = Trim(CtrlText(g_edSize));
                    long long n = 0;
                    try {
                        size_t used = 0;
                        n = std::stoll(sz, &used);
                        if (used != sz.size()) throw 1;
                    } catch (...) {
                        SetWindowTextW(g_errCtl, L"Disk size: type a whole number of GB, 20 or more.");
                        return 0;
                    }
                    if (n < 20) {
                        SetWindowTextW(g_errCtl, L"The ZanOS disk must be at least 20 GB.");
                        return 0;
                    }
                    g_wizardOptions.sizeGB = n;
                    g_wizardOptions.sizeGBSet = true;
                    ShowPage(PG_SOURCE);
                    return 0;
                }
                case PG_SOURCE: {
                    if (g_wizardOptions.fromDisc) {
                        if (!FileExists(JoinPath(g_wizardOptions.discRoot, L"live\\filesystem.squashfs"))) {
                            g_wizardOptions.fromDisc = false;
                            SetWindowTextW(g_errCtl, L"The ZanOS disc is not complete. Use a valid ZanOS ISO file.");
                            return 0;
                        }
                    } else if (g_wizardOptions.isoPath.empty() || !FileExists(g_wizardOptions.isoPath)) {
                        SetWindowTextW(g_errCtl, L"Pick a valid ZanOS ISO file, or insert the ZanOS disc.");
                        return 0;
                    }
                    StartWorker(false);
                    return 0;
                }
                case PG_UCONFIRM:
                    if (!g_uCanRemove) return 0;
                    StartWorker(true);
                    return 0;
                }
            }
        }
        return 0;
    }
    case WM_CLOSE:
        if (g_workerRunning) return 0;  // wait for the worker to finish
        DestroyWindow(hwnd);
        return 0;
    case WM_ZUBI_PROGRESS: {
        int pct = (int)wParam;
        std::wstring* st = (std::wstring*)lParam;
        if (st) {
            if (!st->empty()) SetWindowTextW(g_statusCtl, st->c_str());
            delete st;
        }
        if (pct < 0) {
            SendMessageW(g_progressCtl, PBM_SETMARQUEE, TRUE, 30);
        } else {
            SendMessageW(g_progressCtl, PBM_SETMARQUEE, FALSE, 0);
            SendMessageW(g_progressCtl, PBM_SETPOS, (WPARAM)pct, 0);
        }
        return 0;
    }
    case WM_ZUBI_LOG: {
        std::wstring* s = (std::wstring*)lParam;
        if (s && g_hwndLog) {
            int len = GetWindowTextLengthW(g_hwndLog);
            SendMessageW(g_hwndLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);
            SendMessageW(g_hwndLog, EM_REPLACESEL, FALSE, (LPARAM)s->c_str());
            SendMessageW(g_hwndLog, WM_VSCROLL, SB_BOTTOM, 0);
        }
        delete s;
        return 0;
    }
    case WM_ZUBI_DONE: {
        g_workerRunning = false;
        g_finishRc = (int)wParam;
        if (g_isUninstall) {
            HWND txt = g_pageCtl[PG_UFINISH][0];
            if (g_finishRc == 0) {
                SetWindowTextW(txt, L"ZanOS was removed.\n\nWindows and all other files were not changed.\nThe boot menu is clean.");
            } else {
                SetWindowTextW(txt, L"The uninstall did not finish.\nSee the messages below for details.");
            }
            ShowPage(PG_UFINISH);
        } else {
            HWND txt = g_pageCtl[PG_FINISH][0];
            if (g_finishRc == 0) {
                SetWindowTextW(txt, L"ZanOS is installed.\n\nRestart the computer to start ZanOS from the boot menu.\nThe first start takes several minutes. Windows stays the normal start.");
            } else {
                SetWindowTextW(txt, L"The install did not finish.\nSee the messages below. Any partial files were removed.");
            }
            ShowPage(PG_FINISH);
        }
        return 0;
    }
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

// ------------------------------------------------------------
//  Simple log window (used by --dry-run)
// ------------------------------------------------------------
static LRESULT CALLBACK ZubiMainWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE: {
        g_hwndLog = CreateWindowExW(0, L"EDIT", L"",
                                    WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL |
                                        ES_READONLY | WS_VSCROLL | ES_WANTRETURN,
                                    0, 0, 0, 0, hwnd, (HMENU)1, g_hInstance, nullptr);
        if (g_hwndLog) {
            HFONT hf = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
            SendMessageW(g_hwndLog, WM_SETFONT, (WPARAM)hf, TRUE);
        }
        return 0;
    }
    case WM_SIZE: {
        if (g_hwndLog) {
            RECT rc;
            GetClientRect(hwnd, &rc);
            MoveWindow(g_hwndLog, 0, 0, rc.right, rc.bottom, TRUE);
        }
        return 0;
    }
    case WM_ZUBI_LOG: {
        std::wstring* s = (std::wstring*)lParam;
        if (s && g_hwndLog) {
            int len = GetWindowTextLengthW(g_hwndLog);
            SendMessageW(g_hwndLog, EM_SETSEL, (WPARAM)len, (LPARAM)len);
            SendMessageW(g_hwndLog, EM_REPLACESEL, FALSE, (LPARAM)s->c_str());
            SendMessageW(g_hwndLog, WM_VSCROLL, SB_BOTTOM, 0);
        }
        delete s;
        return 0;
    }
    case WM_ZUBI_PROGRESS: {
        std::wstring* s = (std::wstring*)lParam;
        delete s;
        return 0;
    }
    case WM_CLOSE:
        if (g_workerRunning) return 0;
        DestroyWindow(hwnd);
        return 0;
    case WM_ZUBI_DONE:
        g_workerRunning = false;
        MessageBoxW(hwnd, L"ZanOS Zubi finished. See the window for details.",
                    L"Zubi", MB_OK | MB_ICONINFORMATION);
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static long long ReadConfigSizeMB(const std::wstring& path)
{
    if (!FileExists(path)) return 0;
    std::wstring text;
    try { text = ReadTextUtf8(path); } catch (...) { return 0; }
    long long size = 0;
    std::wstringstream ss(text);
    std::wstring line;
    while (std::getline(ss, line)) {
        line = Trim(line);
        if (line.rfind(L"size_mb=", 0) == 0) {
            std::wstring v = Trim(line.substr(8));
            try {
                size_t used = 0;
                long long n = std::stoll(v, &used);
                size = (used == v.size() && n > 0) ? n : 0;
            } catch (...) { size = 0; }
        }
    }
    return size;
}

// Current ZanOS disk size in GB: from root.disk when it exists, else from
// zubi.conf (before the first start). Returns 0 when neither is found.
static long long DiskSizeGB(const std::wstring& installDir)
{
    std::wstring disk = JoinPath(JoinPath(installDir, L"disks"), L"root.disk");
    if (FileExists(disk)) {
        uint64_t bytes = FileSizeOf(disk);
        if (bytes > 0) return (long long)((bytes + (1ULL << 30) - 1) >> 30);
    }
    long long mb = ReadConfigSizeMB(JoinPath(installDir, L"zubi.conf"));
    if (mb > 0) return (mb + 1023) / 1024;
    return 0;
}

static std::wstring DriveRootOf(const std::wstring& path)
{
    std::wstring p = FullPath(path);
    if (p.size() >= 2 && p[1] == L':' &&
        ((p[0] >= L'A' && p[0] <= L'Z') || (p[0] >= L'a' && p[0] <= L'z'))) {
        return std::wstring(1, p[0]) + L":";
    }
    return L"C:";
}

static void WriteTextFileUtf8(const std::wstring& path, const std::wstring& text)
{
    WriteTextUtf8(path, text);
}


// ------------------------------------------------------------
//  Safer resize helpers: lock file, atomic config update, free-space check
// ------------------------------------------------------------
struct ResizeLock {
    std::wstring path;
    HANDLE h = INVALID_HANDLE_VALUE;
    bool acquired = false;
    ResizeLock(const std::wstring& installDir)
    {
        path = JoinPath(installDir, L"resize.lock");
        // Remove a stale lock left by a crashed resize.
        if (FileExists(path)) {
            HANDLE rh = CreateFileW(FsPath(path).c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr,
                                    OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            bool stale = true;
            if (rh != INVALID_HANDLE_VALUE) {
                char buf[64] = { 0 };
                DWORD n = 0;
                if (ReadFile(rh, buf, 63, &n, nullptr) && n > 0) {
                    buf[n] = '\0';
                    try {
                        DWORD pid = (DWORD)std::stoul(std::string(buf, n));
                        HANDLE ph = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
                        if (ph) {
                            CloseHandle(ph);
                            stale = false; // process still alive
                        } else if (GetLastError() != ERROR_INVALID_PARAMETER) {
                            stale = false; // access denied: assume alive
                        }
                    } catch (...) {
                        stale = true;
                    }
                }
                CloseHandle(rh);
            }
            if (stale) DeleteFileW(FsPath(path).c_str());
        }
        h = CreateFileW(FsPath(path).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW,
                        FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            acquired = true;
            std::string pidStr = std::to_string(GetCurrentProcessId());
            DWORD w = 0;
            WriteFile(h, pidStr.c_str(), (DWORD)pidStr.size(), &w, nullptr);
        }
    }
    ~ResizeLock()
    {
        if (h != INVALID_HANDLE_VALUE) CloseHandle(h);
        if (acquired) DeleteFileW(FsPath(path).c_str());
    }
};

static void UpdateConfigAtomic(const std::wstring& conf, long long newSizeGB)
{
    std::wstring text = ReadTextUtf8(conf);
    std::wstring out;
    bool found = false;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t nl = text.find(L'\n', pos);
        bool last = (nl == std::wstring::npos);
        std::wstring line = last ? text.substr(pos) : text.substr(pos, nl - pos);
        bool cr = !line.empty() && line.back() == L'\r';
        std::wstring plain = cr ? line.substr(0, line.size() - 1) : line;
        if (Trim(plain).rfind(L"size_mb=", 0) == 0) {
            out += L"size_mb=" + std::to_wstring(newSizeGB * 1024);
            if (cr) out += L"\r";
            out += L"\n";
            found = true;
        } else {
            out += line;
            if (!last) out += L"\n";
        }
        if (last) break;
        pos = nl + 1;
    }
    if (!found) {
        if (!out.empty() && out.back() != L'\n') out += L"\n";
        out += L"size_mb=" + std::to_wstring(newSizeGB * 1024) + L"\n";
    }
    std::wstring tmp = conf + L".tmp";
    WriteTextUtf8(tmp, out);
    if (!MoveFileExW(FsPath(tmp).c_str(), FsPath(conf).c_str(),
                     MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH)) {
        DWORD e = GetLastError();
        DeleteFileW(FsPath(tmp).c_str());
        Fail(L"Could not update " + conf + L": " + Win32Err(e));
    }
}

// Perform the resize. Returns true when root.disk grew and ZanOS must grow
// the file system on the next start; returns false when only the saved size
// changed (ZanOS has not had its first start yet). Throws ZubiError on failure.
// dryRun only checks. freeBytesOverride < 0 uses the real free space; the
// self-test uses it to test the low-space error without a full drive.
static bool DoResizeEx(const std::wstring& installDir, long long current, long long newSize,
                       bool dryRun, long long freeBytesOverride)
{
    if (newSize < 20) {
        Fail(L"The ZanOS disk must be at least 20 GB.");
    }

    std::wstring disk = JoinPath(JoinPath(installDir, L"disks"), L"root.disk");
    std::wstring conf = JoinPath(installDir, L"zubi.conf");
    bool hasDisk = FileExists(disk);
    bool hasConf = FileExists(conf);
    if (!hasDisk && !hasConf) {
        Fail(L"ZanOS was not found in " + installDir + L". Install ZanOS first.");
    }

    long long actual = DiskSizeGB(installDir);
    if (actual <= 0) actual = current;
    if (actual <= 0) actual = 20;
    if (newSize < actual) {
        Fail(L"Shrinking is not supported. Pick " + std::to_wstring(actual) + L" GB or more.");
    }

    // Free-space check on the drive that holds the install, before changes.
    if (hasDisk) {
        std::wstring drive = DriveRootOf(installDir);
        DriveInfo di = GetDriveInfo(drive);
        long long extra = newSize - actual;
        if (extra < 0) extra = 0;
        unsigned long long needed = (unsigned long long)(extra + 1) * (1ULL << 30);
        unsigned long long freeBytes = freeBytesOverride >= 0
            ? (unsigned long long)freeBytesOverride : di.freeBytes;
        if (di.exists && di.totalBytes > 0 && freeBytes < needed) {
            Fail(L"Not enough free space on " + drive + L". Need " +
                 std::to_wstring(extra + 1) + L" GB more.");
        }
    }

    if (dryRun) return hasDisk;

    // Lock before changing anything.
    ResizeLock lock(installDir);
    if (!lock.acquired) {
        Fail(L"Another resize is already running (lock file: " + JoinPath(installDir, L"resize.lock") + L").");
    }

    // Grow root.disk when the first start has already made it.
    if (hasDisk) {
        uint64_t want = (uint64_t)newSize * (1ULL << 30);
        uint64_t have = FileSizeOf(disk);
        if (have < want) {
            HANDLE h = CreateFileW(FsPath(disk).c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                                   OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
            if (h == INVALID_HANDLE_VALUE) {
                Fail(L"Could not open " + disk + L": " + LastErr());
            }
            LARGE_INTEGER li;
            li.QuadPart = (LONGLONG)want;
            bool ok = SetFilePointerEx(h, li, nullptr, FILE_BEGIN) && SetEndOfFile(h);
            DWORD e = GetLastError();
            CloseHandle(h);
            if (!ok) {
                Fail(L"Could not resize " + disk + L": " + Win32Err(e));
            }
            if (FileSizeOf(disk) < want) {
                Fail(L"Could not verify the new size of " + disk + L".");
            }
        }
    }

    // Update the saved size while zubi.conf is still there (first start).
    if (hasConf) {
        UpdateConfigAtomic(conf, newSize);
    }

    // Tell ZanOS to grow its file system on the next start.
    if (hasDisk) {
        std::wstring marker = JoinPath(installDir, L"resize.pending");
        WriteTextUtf8(marker, std::to_wstring(newSize));
    }
    return hasDisk;
}

static bool DoResize(const std::wstring& installDir, long long current, long long newSize, bool dryRun)
{
    return DoResizeEx(installDir, current, newSize, dryRun, -1);
}

static LRESULT CALLBACK ResizeWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE: {
        g_resizeFont = CreateFontW(-15, 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                   CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
        g_resizeTitleFont = CreateFontW(-22, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                                       CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

        int y = 100;
        std::wstring info = L"Install folder: " + g_resizeInstallDir;
        HWND hInfo = CreateWindowExW(0, L"STATIC", info.c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT,
                                     28, y, 484, 20, hwnd, nullptr, g_hInstance, nullptr);
        if (hInfo && g_resizeFont) SendMessageW(hInfo, WM_SETFONT, (WPARAM)g_resizeFont, TRUE);
        y += 26;
        std::wstring cur = L"Current size: " + std::to_wstring(g_resizeCurrent) + L" GB";
        HWND hCur = CreateWindowExW(0, L"STATIC", cur.c_str(), WS_CHILD | WS_VISIBLE | SS_LEFT,
                                    28, y, 484, 20, hwnd, nullptr, g_hInstance, nullptr);
        if (hCur && g_resizeFont) SendMessageW(hCur, WM_SETFONT, (WPARAM)g_resizeFont, TRUE);
        y += 34;
        HWND hLabel = CreateWindowExW(0, L"STATIC", L"New size in GB (20 or more):", WS_CHILD | WS_VISIBLE | SS_LEFT,
                                      28, y + 4, 230, 20, hwnd, nullptr, g_hInstance, nullptr);
        if (hLabel && g_resizeFont) SendMessageW(hLabel, WM_SETFONT, (WPARAM)g_resizeFont, TRUE);
        g_resizeEd = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", std::to_wstring(g_resizeCurrent).c_str(),
                                     WS_CHILD | WS_VISIBLE | WS_TABSTOP | ES_NUMBER | ES_AUTOHSCROLL,
                                     270, y, 120, 28, hwnd, (HMENU)(INT_PTR)ID_RESIZE_ED, g_hInstance, nullptr);
        if (g_resizeEd && g_resizeFont) SendMessageW(g_resizeEd, WM_SETFONT, (WPARAM)g_resizeFont, TRUE);
        y += 44;
        HWND hNote = CreateWindowExW(0, L"STATIC",
                                     L"Shrinking is not supported. ZanOS grows its file system on the next start.",
                                     WS_CHILD | WS_VISIBLE | SS_LEFT, 28, y, 484, 36, hwnd, nullptr, g_hInstance, nullptr);
        if (hNote && g_resizeFont) SendMessageW(hNote, WM_SETFONT, (WPARAM)g_resizeFont, TRUE);
        HWND hResize = CreateWindowExW(0, L"BUTTON", L"Resize", WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_DEFPUSHBUTTON,
                                       28, 306, 120, 34, hwnd, (HMENU)(INT_PTR)ID_RESIZE_BTN, g_hInstance, nullptr);
        HWND hCancel = CreateWindowExW(0, L"BUTTON", L"Cancel", WS_CHILD | WS_VISIBLE | WS_TABSTOP,
                                       160, 306, 120, 34, hwnd, (HMENU)(INT_PTR)ID_RESIZE_CANCEL, g_hInstance, nullptr);
        if (hResize && g_resizeFont) SendMessageW(hResize, WM_SETFONT, (WPARAM)g_resizeFont, TRUE);
        if (hCancel && g_resizeFont) SendMessageW(hCancel, WM_SETFONT, (WPARAM)g_resizeFont, TRUE);
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        RECT hdr = { 0, 0, 540, 84 };
        FillSolidRect(dc, hdr, RGB(15, 35, 68));
        RECT acc = { 0, 84, 540, 90 };
        FillSolidRect(dc, acc, RGB(0, 153, 204));
        RECT body = { 0, 90, 540, 360 };
        FillRect(dc, &body, (HBRUSH)GetStockObject(WHITE_BRUSH));
        RECT foot = { 0, 290, 540, 360 };
        FillSolidRect(dc, foot, RGB(245, 247, 250));
        RECT sep = { 0, 290, 540, 291 };
        FillSolidRect(dc, sep, RGB(210, 218, 230));
        if (g_appIcon) {
            DrawIconEx(dc, 24, 24, g_appIcon, 36, 36, 0, nullptr, DI_NORMAL);
        }
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        SelectObject(dc, g_resizeTitleFont ? g_resizeTitleFont : (HFONT)GetStockObject(DEFAULT_GUI_FONT));
        RECT r = { 70, 16, 520, 46 };
        DrawTextW(dc, L"ZanOS", -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        SelectObject(dc, g_resizeFont ? g_resizeFont : (HFONT)GetStockObject(DEFAULT_GUI_FONT));
        SetTextColor(dc, RGB(195, 218, 245));
        r = { 70, 48, 520, 74 };
        DrawTextW(dc, L"Resize ZanOS disk", -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_CTLCOLORSTATIC: {
        HDC dc = (HDC)wParam;
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(30, 30, 30));
        return (LRESULT)GetStockObject(WHITE_BRUSH);
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        if (id == ID_RESIZE_BTN) {
            wchar_t buf[64] = L"";
            GetWindowTextW(g_resizeEd, buf, 64);
            std::wstring sz = Trim(buf);
            long long newSize = 0;
            try {
                size_t used = 0;
                newSize = std::stoll(sz, &used);
                if (used != sz.size()) throw 1;
            } catch (...) {
                MessageBoxW(hwnd, L"The disk size is not a number.", L"Resize ZanOS", MB_OK | MB_ICONERROR);
                return 0;
            }
            if (newSize == g_resizeCurrent) {
                MessageBoxW(hwnd, L"The size is already that value. Nothing to do.", L"Resize ZanOS", MB_OK | MB_ICONINFORMATION);
                return 0;
            }
            bool grew = false;
            try {
                grew = DoResize(g_resizeInstallDir, g_resizeCurrent, newSize, false);
            } catch (const ZubiError& e) {
                MessageBoxW(hwnd, e.msg.c_str(), L"Resize ZanOS", MB_OK | MB_ICONERROR);
                return 0;
            }
            std::wstring msg = grew
                ? L"ZanOS resized to " + std::to_wstring(newSize) + L" GB.\nIts file system will grow on the next start."
                : L"ZanOS disk size set to " + std::to_wstring(newSize) + L" GB.\nZanOS will make root.disk at this size on its first start.";
            MessageBoxW(hwnd, msg.c_str(), L"Resize ZanOS", MB_OK | MB_ICONINFORMATION);
            DestroyWindow(hwnd);
        }
        if (id == ID_RESIZE_CANCEL) DestroyWindow(hwnd);
        return 0;
    }
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static long long ParsePendingSizeGB(const std::wstring& text)
{
    std::wstring t = Trim(text);
    long long n = 0;
    try { n = std::stoll(t); } catch (...) { n = 0; }
    if (n < 0) n = 0;
    return n;
}

static std::wstring ReadResultValue(const std::wstring& path, const std::wstring& key)
{
    std::wifstream in(path.c_str());
    std::wstring line;
    while (std::getline(in, line)) {
        std::wstring t = Trim(line);
        if (t.rfind(key + L"=", 0) == 0) {
            return Trim(t.substr(key.size() + 1));
        }
    }
    return L"";
}

// Check, on the Windows side, that the resize really took effect after a reboot.
static bool VerifyResizeGrowth(const std::wstring& installDir, std::wstring& report)
{
    std::wstring disk = JoinPath(JoinPath(installDir, L"disks"), L"root.disk");
    std::wstring conf = JoinPath(installDir, L"zubi.conf");
    std::wstring pending = JoinPath(installDir, L"resize.pending");
    std::wstring result = JoinPath(installDir, L"resize.result");

    report.clear();
    bool ok = true;

    if (!FileExists(disk)) {
        report += L"root.disk is missing.\r\n";
        ok = false;
        report = L"FAIL: " + report;
        return false;
    }
    uint64_t diskBytes = FileSizeOf(disk);
    long long confMB = ReadConfigSizeMB(conf);
    uint64_t confBytes = (uint64_t)confMB * 1024ULL * 1024ULL;

    report += L"root.disk size: " + std::to_wstring(diskBytes) + L" bytes\r\n";
    report += L"zubi.conf size_mb: " + std::to_wstring(confMB) + L" (" + std::to_wstring(confBytes) + L" bytes)\r\n";

    if (confBytes > 0 && diskBytes < confBytes) {
        report += L"FAIL: root.disk is smaller than zubi.conf asks for.\r\n";
        ok = false;
    }

    if (FileExists(pending)) {
        std::wifstream in(pending.c_str());
        std::wstring txt((std::istreambuf_iterator<wchar_t>(in)), std::istreambuf_iterator<wchar_t>());
        long long pendingGB = ParsePendingSizeGB(txt);
        report += L"resize.pending still present: " + std::to_wstring(pendingGB) + L" GB (grow has not run yet).\r\n";
        ok = false;
    } else {
        report += L"resize.pending is gone (grow ran).\r\n";
    }

    if (FileExists(result)) {
        std::wstring status = ReadResultValue(result, L"status");
        std::wstring devBefore = ReadResultValue(result, L"device_before");
        std::wstring devAfter = ReadResultValue(result, L"device_after");
        std::wstring fsBefore = ReadResultValue(result, L"filesystem_before");
        std::wstring fsAfter = ReadResultValue(result, L"filesystem_after");
        report += L"grow result status: " + (status.empty() ? L"(missing)" : status) + L"\r\n";
        report += L"device: " + devBefore + L" -> " + devAfter + L" bytes\r\n";
        report += L"filesystem: " + fsBefore + L" -> " + fsAfter + L" bytes\r\n";
        if (status != L"OK") {
            report += L"FAIL: grow did not report OK.\r\n";
            ok = false;
        }
        try {
            if (std::stoull(devAfter) <= std::stoull(devBefore)) {
                report += L"FAIL: root.disk did not grow.\r\n";
                ok = false;
            }
        } catch (...) {}
        try {
            if (std::stoull(fsAfter) <= std::stoull(fsBefore)) {
                report += L"FAIL: the file system did not grow.\r\n";
                ok = false;
            }
        } catch (...) {}
    } else {
        report += L"No resize.result file yet (reboot into ZanOS first).\r\n";
        ok = false;
    }

    report = (ok ? L"OK: " : L"FAIL: ") + report;
    return ok;
}

static int RunSelfTestResize()
{
    g_selfTestFails = 0;
    Check(NormalizeDriveLetter(L"c:") == L"C:", "normalize c:");
    Check(ParsePendingSizeGB(L"  80  \r\n") == 80, "parse pending size");
    Check(ParsePendingSizeGB(L"abc") == 0, "reject bad pending size");
    Check(ReadResultValue(L"", L"status").empty(), "read missing result value");
    std::wstring cfg = MakeZubiConfig(L"alice", L"Alice Smith", L"alice-pc", L"s3cret=", 24576);
    Check(cfg.find(L"size_mb=24576\n") != std::wstring::npos, "config size line");

    // Read and change an install before the first start (zubi.conf only).
    {
        wchar_t tmpRoot[MAX_PATH + 1];
        DWORD tn = GetTempPathW(MAX_PATH, tmpRoot);
        std::wstring base = tn > 0 ? std::wstring(tmpRoot, tn) : L".";
        std::wstring dir = JoinPath(base, L"zanos-resize-selftest-" + std::to_wstring(GetCurrentProcessId()));
        TryDeleteTree(dir);
        MakeDirs(JoinPath(dir, L"disks"));
        std::wstring conf = JoinPath(dir, L"zubi.conf");
        WriteTextUtf8(conf, MakeZubiConfig(L"alice", L"J\u00e9r\u00f4me", L"alice-pc", L"p\u00e4ss=", 24 * 1024));
        Check(ReadConfigSizeMB(conf) == 24576, "read config size in MB");
        Check(DiskSizeGB(dir) == 24, "read config size in GB");
        bool grew = DoResize(dir, 24, 30, false);
        Check(!grew, "resize before first start changes config only");
        Check(ReadConfigSizeMB(conf) == 30 * 1024, "write new config size");
        std::wstring text = ReadTextUtf8(conf);
        Check(text.find(L"fullname=J\u00e9r\u00f4me\n") != std::wstring::npos, "keep UTF-8 full name");
        Check(text.find(L"password=p\u00e4ss=\n") != std::wstring::npos, "keep UTF-8 password");
        Check(text.find(L"username=alice\n") != std::wstring::npos &&
                  text.find(L"hostname=alice-pc\n") != std::wstring::npos,
              "keep other config lines");
        Check(!FileExists(JoinPath(dir, L"resize.pending")), "no pending marker before first start");
        Check(!FileExists(JoinPath(JoinPath(dir, L"disks"), L"root.disk")), "no disk made before first start");
        bool threwShrink = false;
        try { DoResize(dir, 30, 24, true); } catch (const ZubiError&) { threwShrink = true; }
        Check(threwShrink, "reject shrink");
        bool threwMissing = false;
        bool saidMissing = false;
        try {
            DoResize(JoinPath(dir, L"missing"), 24, 30, true);
        } catch (const ZubiError& e) {
            threwMissing = true;
            saidMissing = e.msg.find(L"was not found") != std::wstring::npos;
        }
        Check(threwMissing, "reject missing install");
        Check(saidMissing, "missing install error message");
        TryDeleteTree(dir);
    }

    // A read-only zubi.conf must make the resize fail and change nothing.
    {
        wchar_t tmpRoot[MAX_PATH + 1];
        DWORD tn = GetTempPathW(MAX_PATH, tmpRoot);
        std::wstring base = tn > 0 ? std::wstring(tmpRoot, tn) : L".";
        std::wstring dir = JoinPath(base, L"zanos-resize-selftest-ro-" + std::to_wstring(GetCurrentProcessId()));
        TryDeleteTree(dir);
        MakeDirs(dir);
        std::wstring conf = JoinPath(dir, L"zubi.conf");
        WriteTextUtf8(conf, MakeZubiConfig(L"alice", L"Alice", L"alice-pc", L"s3cret", 24 * 1024));
        SetFileAttributesW(FsPath(conf).c_str(), FILE_ATTRIBUTE_READONLY);
        bool threwReadOnly = false;
        bool saidUpdate = false;
        try {
            DoResize(dir, 24, 30, false);
        } catch (const ZubiError& e) {
            threwReadOnly = true;
            saidUpdate = e.msg.find(L"Could not update") != std::wstring::npos;
        }
        Check(threwReadOnly, "reject read-only config");
        Check(saidUpdate, "read-only config error message");
        Check(ReadConfigSizeMB(conf) == 24576, "read-only config keeps its size");
        Check(!FileExists(JoinPath(dir, L"resize.lock")), "read-only config leaves no lock file");
        Check(!FileExists(conf + L".tmp"), "read-only config leaves no temp file");
        SetFileAttributesW(FsPath(conf).c_str(), FILE_ATTRIBUTE_NORMAL);
        TryDeleteTree(dir);
    }

    // Grow an existing root.disk (a sparse test file uses almost no space).
    {
        wchar_t tmpRoot[MAX_PATH + 1];
        DWORD tn = GetTempPathW(MAX_PATH, tmpRoot);
        std::wstring base = tn > 0 ? std::wstring(tmpRoot, tn) : L".";
        std::wstring dir = JoinPath(base, L"zanos-resize-selftest-disk-" + std::to_wstring(GetCurrentProcessId()));
        TryDeleteTree(dir);
        MakeDirs(JoinPath(dir, L"disks"));
        std::wstring disk = JoinPath(JoinPath(dir, L"disks"), L"root.disk");
        const uint64_t baseBytes = 20ULL << 30;
        bool made = false;
        HANDLE h = CreateFileW(FsPath(disk).c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h != INVALID_HANDLE_VALUE) {
            DWORD bytes = 0;
            DeviceIoControl(h, FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, &bytes, nullptr);
            LARGE_INTEGER li;
            li.QuadPart = (LONGLONG)baseBytes;
            made = SetFilePointerEx(h, li, nullptr, FILE_BEGIN) && SetEndOfFile(h);
            CloseHandle(h);
        }
        if (made && FileSizeOf(disk) == baseBytes) {
            Check(DiskSizeGB(dir) == 20, "read disk size in GB");
            // Low free space must fail before any change (test override: 1 GiB free).
            bool threwLowSpace = false;
            bool saidSpace = false;
            try {
                DoResizeEx(dir, 20, 21, false, (long long)(1ULL << 30));
            } catch (const ZubiError& e) {
                threwLowSpace = true;
                saidSpace = e.msg.find(L"Not enough free space") != std::wstring::npos;
            }
            Check(threwLowSpace, "reject low free space");
            Check(saidSpace, "low free space error message");
            Check(FileSizeOf(disk) == baseBytes, "low free space keeps disk size");
            Check(!FileExists(JoinPath(dir, L"resize.pending")), "low free space writes no pending marker");
            Check(!FileExists(JoinPath(dir, L"resize.lock")), "low free space leaves no lock file");
            DriveInfo di = GetDriveInfo(DriveRootOf(dir));
            if (di.exists && di.totalBytes > 0 && di.freeBytes >= (3ULL << 30)) {
                bool grew = DoResize(dir, 20, 21, false);
                Check(grew, "resize grows root.disk");
                Check(FileSizeOf(disk) == (21ULL << 30), "root.disk has the new size");
                std::wstring pend = JoinPath(dir, L"resize.pending");
                Check(FileExists(pend) && Trim(ReadTextUtf8(pend)) == L"21", "write pending size in GB");
                Check(DiskSizeGB(dir) == 21, "read new disk size in GB");
                bool threwShrink = false;
                try { DoResize(dir, 21, 20, true); } catch (const ZubiError&) { threwShrink = true; }
                Check(threwShrink, "reject shrink after grow");
            } else {
                OutLine(L"SKIP disk growth test (not enough free space on the temp drive).");
            }
        } else {
            OutLine(L"SKIP disk growth test (could not make a sparse test file).");
        }
        TryDeleteTree(dir);
    }

    if (g_selfTestFails > 0) {
        OutLine(L"Self-test failed: " + std::to_wstring(g_selfTestFails) + L" check(s).");
        return 1;
    }
    OutLine(L"Self-test OK.");
    return 0;
}

static std::wstring ResolveInstallDir(int argc, wchar_t** argv)
{
    std::wstring dir = L"C:\\ZanOS";
    std::wstring s;
    if (RegGetString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ZanOS\\Zubi", L"InstallDir", s)) dir = s;
    for (int i = 1; i < argc; ++i) {
        if (IEquals(argv[i], L"--install-dir") && i + 1 < argc && argv[i + 1][0]) {
            dir = FullPath(argv[i + 1]);
        }
    }
    return dir;
}

static int RunResizeUtility(int argc, wchar_t** argv)
{
    if (HasArg(argc, argv, L"--selftest")) {
        return RunSelfTestResize();
    }
    if (HasArg(argc, argv, L"--verify")) {
        std::wstring installDir = ResolveInstallDir(argc, argv);
        std::wstring report;
        bool ok = VerifyResizeGrowth(installDir, report);
        OutLine(report);
        return ok ? 0 : 1;
    }
    if (HasArg(argc, argv, L"--help") || HasArg(argc, argv, L"-h")) {
        OutLine(L"Resize ZanOS disk");
        OutLine(L"");
        OutLine(L"  Resize-ZanOS.exe [options]");
        OutLine(L"    --size-gb N           New disk size in GB, 20 or more.");
        OutLine(L"    --install-dir PATH    Zubi install folder (default: saved folder or C:\\ZanOS).");
        OutLine(L"    --dry-run             Check the resize; change nothing.");
        OutLine(L"    --verify              Check that root.disk and the file system grew after reboot.");
        OutLine(L"    --selftest            Test the program itself; change nothing.");
        OutLine(L"    --help                Show this text.");
        return 0;
    }

    std::wstring installDir = ResolveInstallDir(argc, argv);
    g_resizeInstallDir = installDir;

    long long current = DiskSizeGB(installDir);
    if (current <= 0) current = 24;
    g_resizeCurrent = current;

    bool dryRun = HasArg(argc, argv, L"--dry-run");
    long long cliSize = 0;
    bool haveCli = false;
    for (int i = 1; i < argc; ++i) {
        if (IEquals(argv[i], L"--size-gb") && i + 1 < argc) {
            try {
                size_t used = 0;
                std::wstring v = argv[i + 1];
                long long n = std::stoll(v, &used);
                if (used == v.size()) { cliSize = n; haveCli = true; }
            } catch (...) {}
        }
    }

    if (haveCli) {
        if (cliSize == current) {
            MessageBoxW(nullptr, L"The size is already that value. Nothing to do.", L"Resize ZanOS", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        if (dryRun) {
            try {
                DoResize(installDir, current, cliSize, true);
            } catch (const ZubiError& e) {
                MessageBoxW(nullptr, e.msg.c_str(), L"Resize ZanOS", MB_OK | MB_ICONERROR);
                return 1;
            }
            std::wstring m = L"Dry run: would resize ZanOS to " + std::to_wstring(cliSize) + L" GB.";
            MessageBoxW(nullptr, m.c_str(), L"Resize ZanOS", MB_OK | MB_ICONINFORMATION);
            return 0;
        }
        bool grew = false;
        try {
            grew = DoResize(installDir, current, cliSize, false);
        } catch (const ZubiError& e) {
            MessageBoxW(nullptr, e.msg.c_str(), L"Resize ZanOS", MB_OK | MB_ICONERROR);
            return 1;
        }
        std::wstring m = grew
            ? L"ZanOS resized to " + std::to_wstring(cliSize) + L" GB.\nIts file system will grow on the next start."
            : L"ZanOS disk size set to " + std::to_wstring(cliSize) + L" GB.\nZanOS will make root.disk at this size on its first start.";
        MessageBoxW(nullptr, m.c_str(), L"Resize ZanOS", MB_OK | MB_ICONINFORMATION);
        return 0;
    }

    RegisterZubiWindowClass(ResizeWndProc, L"ZubiResize");

    RECT rc = { 0, 0, 540, 360 };
    AdjustWindowRectEx(&rc, WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU, FALSE, 0);
    HWND hwnd = CreateWindowExW(WS_EX_CONTROLPARENT | WS_EX_TOPMOST, L"ZubiResize", L"Resize ZanOS",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU,
                                CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                nullptr, nullptr, g_hInstance, nullptr);
    if (hwnd) {
        CenterWindowOnScreen(hwnd);
        ShowWindow(hwnd, SW_SHOW);
        UpdateWindow(hwnd);
    }

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0)) {
        if (hwnd && IsDialogMessageW(hwnd, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow)
{
    g_hInstance = hInst;
    g_appIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
    g_appIconSmall = (HICON)LoadImageW(hInst, MAKEINTRESOURCEW(1), IMAGE_ICON,
                                       GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_DEFAULTCOLOR);
    g_uiThreadId = GetCurrentThreadId();
    INITCOMMONCONTROLSEX icc{ sizeof(icc), ICC_STANDARD_CLASSES | ICC_PROGRESS_CLASS };
    InitCommonControlsEx(&icc);

    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    g_isUninstall = DetectUninstallMode(argc, argv);
    g_isResize = DetectResizeMode(argc, argv);

    if (g_isResize) {
        bool direct = argv && (HasArg(argc, argv, L"--selftest") || HasArg(argc, argv, L"--help") || HasArg(argc, argv, L"-h") ||
                               HasArg(argc, argv, L"--verify"));
        bool dryRun = argv && HasArg(argc, argv, L"--dry-run");
        if (!direct && !dryRun && !IsAdmin()) {
            Elevate(argc, argv);
            if (argv) LocalFree(argv);
            return 0;
        }
        int rc = RunResizeUtility(argc, argv);
        if (argv) LocalFree(argv);
        return rc;
    }

    // --help and --selftest print to the console and need no window.
    if (argv && RunDirect(argc, argv)) {
        int rc = g_isUninstall ? RunUninstaller(argc, argv) : RunInstaller(argc, argv);
        LocalFree(argv);
        return rc;
    }

    bool dryRun = argv && HasArg(argc, argv, L"--dry-run");

    // Start the elevated copy and exit quietly. Do not show a second window.
    if (!dryRun && !IsAdmin()) {
        Elevate(argc, argv);
        if (argv) LocalFree(argv);
        return 0;
    }

    // Take defaults from the command line, and move an uninstaller that runs
    // from inside C:\ZanOS to the temp folder before any window opens.
    if (argv) {
        try {
            if (g_isUninstall) {
                Options o;
                ParseUninstallArgs(argc, argv, o);
                g_wizardOptions.relocated = o.relocated;
                if (!dryRun) {
                    std::wstring installDir = L"C:\\ZanOS", s;
                    if (RegGetString(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ZanOS\\Zubi", L"InstallDir", s)) {
                        installDir = s;
                    }
                    Options ro;
                    ro.relocated = o.relocated;
                    if (RelocateIfInsideInstallDir(installDir, ro)) {
                        LocalFree(argv);
                        return 0;
                    }
                }
            } else {
                Options o;
                ParseInstallArgs(argc, argv, o);
                g_wizardOptions.userName = o.userName;
                g_wizardOptions.fullName = o.fullName;
                g_wizardOptions.computerName = o.computerName;
                g_wizardOptions.isoPath = o.isoPath;
                g_wizardOptions.sizeGB = o.sizeGB;
                g_wizardOptions.sizeGBSet = o.sizeGBSet;
                g_wizardOptions.noReboot = o.noReboot;
            }
        } catch (const ZubiError&) {
        }
    }

    if (dryRun) {
        RegisterZubiWindowClass(ZubiMainWndProc, L"ZubiMain");

        g_hwndMain = CreateWindowExW(WS_EX_TOPMOST, L"ZubiMain", g_isUninstall ? L"ZanOS Uninstall" : L"ZanOS Setup",
                                     WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                     760, 520, nullptr, nullptr, hInst, nullptr);
        if (g_hwndMain) {
            CenterWindowOnScreen(g_hwndMain);
            ShowWindow(g_hwndMain, nCmdShow);
            UpdateWindow(g_hwndMain);
        }
        g_workerArgs.argc = argc;
        g_workerArgs.argv = argv;
        g_workerArgs.rc = 0;
        g_workerRunning = true;
        HANDLE hThread = CreateThread(nullptr, 0, ZubiWorkerProc, &g_workerArgs, 0, nullptr);
        if (hThread) CloseHandle(hThread);

        MSG msg;
        while (GetMessage(&msg, nullptr, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        if (argv) LocalFree(argv);
        return g_workerArgs.rc;
    }

    RegisterZubiWindowClass(ZubiWizardProc, L"ZubiSetup");

    RECT rc = { 0, 0, WIZ_W, WIZ_H };
    DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
    AdjustWindowRectEx(&rc, style, FALSE, WS_EX_CONTROLPARENT);
    g_hwndMain = CreateWindowExW(WS_EX_CONTROLPARENT | WS_EX_TOPMOST, L"ZubiSetup",
                                 g_isUninstall ? L"ZanOS Uninstall" : L"ZanOS Setup",
                                 style, CW_USEDEFAULT, CW_USEDEFAULT, rc.right - rc.left, rc.bottom - rc.top,
                                 nullptr, nullptr, hInst, nullptr);
    if (g_hwndMain) {
        CenterWindowOnScreen(g_hwndMain);
        ShowWindow(g_hwndMain, SW_SHOW);
        UpdateWindow(g_hwndMain);
    }

    MSG msg;
    while (GetMessage(&msg, nullptr, 0, 0)) {
        if (g_hwndMain && IsDialogMessageW(g_hwndMain, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    if (argv) LocalFree(argv);
    return g_workerArgs.rc;
}
