#include <windows.h>
#include <wchar.h>

// Keep the GUI independent of the current directory and system Python.
int WINAPI wWinMain(HINSTANCE app, HINSTANCE prev, PWSTR args, int show) {
    wchar_t path[32768], cmd[] = L"pythonw.exe launcher.py";
    DWORD n = GetModuleFileNameW(NULL, path, 32768);
    if (!n || n >= 32740) return 1;
    wcscpy(wcsrchr(path, L'\\'), L"\\app");
    if (SetCurrentDirectoryW(path)) {
        wcscat(path, L"\\pythonw.exe");
        STARTUPINFOW si = {sizeof(si)};
        PROCESS_INFORMATION pi = {0};
        if (CreateProcessW(path, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
            CloseHandle(pi.hThread);
            CloseHandle(pi.hProcess);
            return 0;
        }
    }
    MessageBoxW(NULL, L"Extract the complete archive before launching.", L"Floigan Bros.", MB_ICONERROR);
    return 1;
}
