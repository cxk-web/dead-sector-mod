// DeadSectorMod launcher: single-file one-click delivery.
// The mod DLL is appended to this exe as an overlay: [exe][marker][u64 size][dll].
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>
#include <tlhelp32.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void Say(const char* fmt, ...) {
    va_list ap; va_start(ap, fmt);
    char buf[2048]; vsnprintf(buf, sizeof(buf), fmt, ap); va_end(ap);
    printf("%s\n", buf);
    fflush(stdout);
}

static DWORD FindGamePid(const wchar_t* exeName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return 0;
    PROCESSENTRY32W pe{}; pe.dwSize = sizeof(pe);
    DWORD pid = 0;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, exeName) == 0) { pid = pe.th32ProcessID; break; }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    return pid;
}

static void PressEnd() {
    INPUT in[2]{};
    in[0].type = INPUT_KEYBOARD; in[0].ki.wVk = VK_END;
    in[0].ki.wScan = (WORD)MapVirtualKeyW(VK_END, MAPVK_VK_TO_VSC);
    in[1].type = INPUT_KEYBOARD; in[1].ki.wVk = VK_END;
    in[1].ki.wScan = in[0].ki.wScan;
    in[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(1, &in[0], sizeof(INPUT));
    Sleep(70);
    SendInput(1, &in[1], sizeof(INPUT));
}

static bool HasExistingOverlay() {
    if (FindWindowW(L"DeadSectorModOverlay", nullptr) != nullptr) return true;
    HANDLE hm = OpenMutexW(SYNCHRONIZE, FALSE, L"Local\\DeadSectorMod_Alive");
    if (hm) { CloseHandle(hm); return true; }
    return false;
}

static void SignalUnload() {
    HANDLE he = OpenEventW(EVENT_MODIFY_STATE, FALSE, L"Local\\DeadSectorMod_Unload");
    if (he) { SetEvent(he); CloseHandle(he); }
    PressEnd();
}

static bool IsElevated() {
    HANDLE tok = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &tok)) return false;
    TOKEN_ELEVATION el{}; DWORD cb = 0;
    BOOL ok = GetTokenInformation(tok, TokenElevation, &el, sizeof(el), &cb);
    CloseHandle(tok);
    return ok && el.TokenIsElevated != 0;
}

static void EnsureTempDir(wchar_t* outDir, size_t cap) {
    wchar_t tmp[MAX_PATH]{};
    GetTempPathW(MAX_PATH, tmp);
    swprintf(outDir, cap, L"%lsdeadsector", tmp);
    CreateDirectoryW(outDir, nullptr);
}

static void CleanupOldTempFiles(const wchar_t* dir) {
    wchar_t self[MAX_PATH]{};
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    const wchar_t* patterns[2] = { L"DeadSectorMod_runner_*.exe", L"DeadSectorMod_*.dll" };
    for (const wchar_t* pat : patterns) {
        wchar_t mask[MAX_PATH]{};
        if (swprintf(mask, MAX_PATH, L"%ls\\%ls", dir, pat) <= 0) continue;
        WIN32_FIND_DATAW fd{};
        HANDLE h = FindFirstFileW(mask, &fd);
        if (h == INVALID_HANDLE_VALUE) continue;
        do {
            if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
            wchar_t full[MAX_PATH]{};
            if (swprintf(full, MAX_PATH, L"%ls\\%ls", dir, fd.cFileName) <= 0) continue;
            if (_wcsicmp(full, self) == 0) continue;
            DeleteFileW(full); // In-use DLLs/runners fail silently and remain intact
        } while (FindNextFileW(h, &fd));
        FindClose(h);
    }
}

static bool AppendFmtW(wchar_t* buf, size_t cap, size_t& pos, const wchar_t* fmt, ...) {
    if (pos >= cap) return false;
    va_list ap;
    va_start(ap, fmt);
    int w = vswprintf(buf + pos, cap - pos, fmt, ap);
    va_end(ap);
    if (w < 0 || (size_t)w >= cap - pos) {
        buf[cap - 1] = L'\0';
        pos = cap;
        return false;
    }
    pos += (size_t)w;
    return true;
}

static bool IsRunningFromTempDir() {
    wchar_t self[MAX_PATH]{}, dir[MAX_PATH]{};
    if (!GetModuleFileNameW(nullptr, self, MAX_PATH)) return false;
    EnsureTempDir(dir, MAX_PATH);
    size_t n = wcslen(dir);
    return n > 0 && _wcsnicmp(self, dir, n) == 0 && (self[n] == L'\\' || self[n] == L'/');
}

static bool IsDllLoadedInProcess(DWORD pid, const wchar_t* dllPath) {
    const wchar_t* baseName = wcsrchr(dllPath, L'\\');
    if (!baseName) baseName = wcsrchr(dllPath, L'/');
    baseName = baseName ? (baseName + 1) : dllPath;
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snap == INVALID_HANDLE_VALUE) return false;
    MODULEENTRY32W me{}; me.dwSize = sizeof(me);
    bool found = false;
    if (Module32FirstW(snap, &me)) {
        do {
            if (_wcsicmp(me.szModule, baseName) == 0 || _wcsicmp(me.szExePath, dllPath) == 0) {
                found = true;
                break;
            }
        } while (Module32NextW(snap, &me));
    }
    CloseHandle(snap);
    return found;
}

static int InjectDll(DWORD pid, const wchar_t* dllPath, DWORD* outErr) {
    HANDLE hp = OpenProcess(PROCESS_ALL_ACCESS, FALSE, pid);
    if (!hp) {
        DWORD access = PROCESS_CREATE_THREAD | PROCESS_QUERY_INFORMATION |
                       PROCESS_VM_OPERATION | PROCESS_VM_WRITE | PROCESS_VM_READ;
        hp = OpenProcess(access, FALSE, pid);
    }
    if (!hp) {
        DWORD err = GetLastError();
        if (outErr) *outErr = err;
        if (err == ERROR_ACCESS_DENIED) return -1;
        Say("[!] OpenProcess 失败, err=%lu", err);
        return 0;
    }
    size_t cb = (wcslen(dllPath) + 1) * sizeof(wchar_t);
    void* remote = VirtualAllocEx(hp, nullptr, cb, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!remote) {
        DWORD err = GetLastError();
        if (outErr) *outErr = err;
        CloseHandle(hp);
        if (err == ERROR_ACCESS_DENIED) return -1;
        Say("[!] VirtualAllocEx 失败, err=%lu", err);
        return 0;
    }
    if (!WriteProcessMemory(hp, remote, dllPath, cb, nullptr)) {
        DWORD err = GetLastError();
        if (outErr) *outErr = err;
        VirtualFreeEx(hp, remote, 0, MEM_RELEASE);
        CloseHandle(hp);
        if (err == ERROR_ACCESS_DENIED) return -1;
        Say("[!] WriteProcessMemory 失败, err=%lu", err);
        return 0;
    }
    HMODULE k32 = GetModuleHandleW(L"kernel32.dll");
    auto loadLib = (LPTHREAD_START_ROUTINE)(void*)GetProcAddress(k32, "LoadLibraryW");
    HANDLE th = CreateRemoteThread(hp, nullptr, 0, loadLib, remote, 0, nullptr);
    if (!th) {
        DWORD err = GetLastError();
        if (outErr) *outErr = err;
        VirtualFreeEx(hp, remote, 0, MEM_RELEASE);
        CloseHandle(hp);
        if (err == ERROR_ACCESS_DENIED) return -1;
        Say("[!] CreateRemoteThread 失败, err=%lu", err);
        return 0;
    }
    DWORD waitRes = WaitForSingleObject(th, 15000);
    if (waitRes != WAIT_OBJECT_0) {
        // Do NOT free remote path memory while remote LoadLibraryW may still be reading it
        CloseHandle(th);
        CloseHandle(hp);
        Say("[!] LoadLibraryW 等待超时 (wait=%lu)", waitRes);
        return 0;
    }
    DWORD code = 0; GetExitCodeThread(th, &code);
    VirtualFreeEx(hp, remote, 0, MEM_RELEASE);
    CloseHandle(th);
    CloseHandle(hp);
    bool loaded = (code != 0) || IsDllLoadedInProcess(pid, dllPath);
    if (!loaded) {
        Say("[!] LoadLibraryW 返回 0 (路径/架构或依赖异常)");
        return 0;
    }
    Say("[+] 注入成功! pid=%lu hmod_lo=0x%lx", pid, code);
    return 1;
}

static void BuildPayloadMarker(char out[25]) {
    // Split at runtime so the exact 24-byte marker never appears in stub .rdata
    static const char kPartA[] = "DEADSECTORMOD_";
    static const char kPartB[] = "PAYLOAD_v1";
    memcpy(out, kPartA, 14);
    memcpy(out + 14, kPartB, 10);
    out[24] = '\0';
}

static bool ExtractPayload(const wchar_t* outPath) {
    wchar_t self[MAX_PATH];
    if (!GetModuleFileNameW(nullptr, self, MAX_PATH)) { Say("[!] GetModuleFileName 失败"); return false; }
    HANDLE f = CreateFileW(self, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (f == INVALID_HANDLE_VALUE) { Say("[!] 无法读取自身文件"); return false; }
    LARGE_INTEGER sz{};
    if (!GetFileSizeEx(f, &sz) || sz.QuadPart <= 0 || sz.QuadPart > 256LL * 1024 * 1024) {
        Say("[!] 读取自身文件大小异常");
        CloseHandle(f); return false;
    }
    char marker[25];
    BuildPayloadMarker(marker);
    const DWORD markLen = 24;
    char* buf = (char*)malloc((size_t)sz.QuadPart);
    DWORD got = 0;
    if (!buf || !ReadFile(f, buf, (DWORD)sz.QuadPart, &got, nullptr) || got != (DWORD)sz.QuadPart) {
        Say("[!] 读取内置模组失败");
        CloseHandle(f); free(buf); return false;
    }
    CloseHandle(f);
    long long at = -1;
    for (long long i = (long long)got - (long long)markLen - 8; i >= 0; --i) {
        if (!memcmp(buf + i, marker, markLen)) { at = i; break; }
    }
    if (at < 0) { Say("[!] 未找到内置模组载荷 (stub 模式)"); free(buf); return false; }
    unsigned long long dllSize = *(unsigned long long*)(buf + at + markLen);
    long long dllOff = at + markLen + 8;
    if (dllSize == 0 || dllOff + (long long)dllSize > got) { Say("[!] 载荷长度异常"); free(buf); return false; }
    HANDLE o = CreateFileW(outPath, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (o == INVALID_HANDLE_VALUE) { Say("[!] 无法释放文件 %ls (err=%lu)", outPath, GetLastError()); free(buf); return false; }
    DWORD wrote = 0;
    bool ok = WriteFile(o, buf + dllOff, (DWORD)dllSize, &wrote, nullptr) && wrote == dllSize;
    CloseHandle(o); free(buf);
    if (ok) Say("[+] 已释放内置模组: %ls (%llu 字节)", outPath, dllSize);
    return ok;
}

static int Finish(int rc, bool noPause) {
    if (!noPause) {
        if (rc == 0) Sleep(2500);
        else { Say("\n按回车键退出..."); getchar(); }
    }
    return rc;
}

static bool ReexecFromTemp(const wchar_t* extDll, const wchar_t* launchPath, bool noPause, DWORD* outExit) {
    wchar_t self[MAX_PATH], dir[MAX_PATH], runner[MAX_PATH];
    if (!GetModuleFileNameW(nullptr, self, MAX_PATH)) return false;
    EnsureTempDir(dir, MAX_PATH);
    swprintf(runner, MAX_PATH, L"%ls\\DeadSectorMod_runner_%lu.exe", dir, GetCurrentProcessId());
    if (!CopyFileW(self, runner, FALSE)) return false;

    wchar_t cmd[2048]{};
    size_t pos = 0;
    if (!AppendFmtW(cmd, 2048, pos, L"\"%ls\" --reexec", runner)) return false;
    if (noPause && !AppendFmtW(cmd, 2048, pos, L" --no-pause")) return false;
    if (extDll && !AppendFmtW(cmd, 2048, pos, L" --dll \"%ls\"", extDll)) return false;
    if (launchPath && !AppendFmtW(cmd, 2048, pos, L" --launch \"%ls\"", launchPath)) return false;

    STARTUPINFOW si{}; si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    if (!CreateProcessW(runner, cmd, nullptr, nullptr, FALSE, 0, nullptr, dir, &si, &pi)) return false;
    WaitForSingleObject(pi.hProcess, 120000);
    DWORD code = 1; GetExitCodeProcess(pi.hProcess, &code);
    CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
    if (outExit) *outExit = code;
    return true;
}

static bool ElevateSelf(const wchar_t* extDll, const wchar_t* launchPath, bool noPause, DWORD* outExit) {
    wchar_t self[MAX_PATH];
    if (!GetModuleFileNameW(nullptr, self, MAX_PATH)) return false;
    wchar_t params[2048]{};
    size_t pos = 0;
    if (!AppendFmtW(params, 2048, pos, L"--reexec --elevated")) return false;
    if (noPause && !AppendFmtW(params, 2048, pos, L" --no-pause")) return false;
    if (extDll && !AppendFmtW(params, 2048, pos, L" --dll \"%ls\"", extDll)) return false;
    if (launchPath && !AppendFmtW(params, 2048, pos, L" --launch \"%ls\"", launchPath)) return false;

    SHELLEXECUTEINFOW sei{};
    sei.cbSize = sizeof(sei);
    sei.fMask = SEE_MASK_NOCLOSEPROCESS;
    sei.lpVerb = L"runas";
    sei.lpFile = self;
    sei.lpParameters = params;
    sei.nShow = SW_SHOWNORMAL;
    if (!ShellExecuteExW(&sei)) return false;
    if (sei.hProcess) {
        WaitForSingleObject(sei.hProcess, 120000);
        DWORD code = 1; GetExitCodeProcess(sei.hProcess, &code);
        CloseHandle(sei.hProcess);
        if (outExit) *outExit = code;
    }
    return true;
}

int wmain(int argc, wchar_t** argv) {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleTitleW(L"DeadSectorMod 一键注入器");

    const wchar_t* game = L"DeadSectorDemo-Win64-Shipping.exe";
    const wchar_t* launchPath = nullptr;
    const wchar_t* externalDll = nullptr;
    bool eject = false, noPause = false, reexec = false, elevatedFlag = false;

    for (int i = 1; i < argc; ++i) {
        if (!_wcsicmp(argv[i], L"--launch") && i + 1 < argc) launchPath = argv[++i];
        else if (!_wcsicmp(argv[i], L"--dll") && i + 1 < argc) externalDll = argv[++i];
        else if (!_wcsicmp(argv[i], L"--eject")) eject = true;
        else if (!_wcsicmp(argv[i], L"--no-pause")) noPause = true;
        else if (!_wcsicmp(argv[i], L"--reexec")) reexec = true;
        else if (!_wcsicmp(argv[i], L"--elevated")) elevatedFlag = true;
        else if (!_wcsicmp(argv[i], L"--help")) {
            Say("DeadSectorMod [--launch <game.exe>] [--dll <path>] [--eject] [--no-pause]");
            return 0;
        }
    }
    if (eject) {
        SignalUnload();
        Say("[*] 已发送卸载信号 (Event + END)");
        return Finish(0, noPause);
    }

    if (!reexec && !IsRunningFromTempDir()) {
        DWORD subRc = 1;
        if (ReexecFromTemp(externalDll, launchPath, noPause, &subRc)) return (int)subRc;
    }

    Say("==========================================");
    Say("  DeadSectorMod 一键注入器 (UE5)");
    Say("==========================================");

    DWORD pid = FindGamePid(game);
    if (!pid && launchPath) {
        Say("[*] 正在启动游戏: %ls", launchPath);
        STARTUPINFOW si{}; si.cb = sizeof(si);
        PROCESS_INFORMATION pi{};
        wchar_t cmd[1024]; swprintf(cmd, 1024, L"\"%ls\"", launchPath);
        if (CreateProcessW(launchPath, cmd, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi)) {
            CloseHandle(pi.hThread); CloseHandle(pi.hProcess);
            for (int i = 0; i < 120 && !pid; ++i) { Sleep(500); pid = FindGamePid(game); }
            for (int i = 0; i < 60 && !FindWindowW(L"UnrealWindow", nullptr); ++i) Sleep(500);
            Sleep(3000);
        }
    } else if (!pid) {
        Say("[*] 未检测到 DeadSectorDemo-Win64-Shipping.exe，等待启动 (最多 60 秒)...");
        for (int i = 0; i < 120 && !pid; ++i) { Sleep(500); pid = FindGamePid(game); }
        if (pid) {
            for (int i = 0; i < 60 && !FindWindowW(L"UnrealWindow", nullptr); ++i) Sleep(250);
            Sleep(2500);
        }
    }

    if (!pid) {
        Say("[!] 未找到运行中的 DeadSectorDemo-Win64-Shipping.exe，请先启动游戏");
        return Finish(1, noPause);
    }
    Say("[*] 找到 DeadSectorDemo-Win64-Shipping.exe (PID=%lu)", pid);

    if (HasExistingOverlay()) {
        Say("[*] 检测到已加载的旧版模组，正在自动卸载...");
        SignalUnload();
        for (int i = 0; i < 30 && HasExistingOverlay(); ++i) Sleep(100);
        Sleep(250);
    }

    wchar_t dllPath[MAX_PATH];
    if (externalDll) {
        wcsncpy(dllPath, externalDll, MAX_PATH - 1); dllPath[MAX_PATH - 1] = 0;
    } else {
        wchar_t dir[MAX_PATH]; EnsureTempDir(dir, MAX_PATH);
        CleanupOldTempFiles(dir);
        swprintf(dllPath, MAX_PATH, L"%ls\\DeadSectorMod_%lu.dll", dir, GetTickCount());
        if (!ExtractPayload(dllPath)) return Finish(1, noPause);
    }

    DWORD injErr = 0;
    int st = InjectDll(pid, dllPath, &injErr);
    if (st < 0) {
        if (!elevatedFlag && !IsElevated()) {
            Say("[*] 访问被拒绝 (err=%lu)，正在请求管理员权限重试...", injErr);
            DWORD elevRc = 1;
            if (ElevateSelf(externalDll, launchPath, noPause, &elevRc)) return (int)elevRc;
        }
        Say("[!] 注入权限受限 (err=%lu)，请右键「以管理员身份运行」", injErr);
        return Finish(1, noPause);
    }
    if (st == 0) {
        Say("[!] 注入失败");
        return Finish(1, noPause);
    }

    Say("[+] 全部完成！进游戏按 INSERT 开关菜单，按 END 随时卸载");
    return Finish(0, noPause);
}
