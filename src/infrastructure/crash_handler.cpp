#include "crash_handler.h"

#if defined(Q_OS_WIN)
#include <windows.h>
#include <dbghelp.h>

#include <cstring>
#include <cwchar>
#include <string>

#include <QDir>

namespace fasthub::infrastructure {

namespace {

constexpr DWORD kMaxPathChars = 260;

wchar_t g_logDirW[kMaxPathChars] = {};

using MiniDumpWriteDumpFn = BOOL(WINAPI *)(HANDLE, DWORD, HANDLE, MINIDUMP_TYPE,
                                           PMINIDUMP_EXCEPTION_INFORMATION,
                                           PMINIDUMP_USER_STREAM_INFORMATION,
                                           PMINIDUMP_CALLBACK_INFORMATION);

MiniDumpWriteDumpFn g_dumpFn = nullptr;
HMODULE g_dbghelp = nullptr;

void writeCrashLog(const char *text) {
    if (!g_logDirW[0]) {
        return;
    }
    wchar_t path[kMaxPathChars] = {};
    swprintf(path, kMaxPathChars, L"%ls\\crash.log", g_logDirW);
    HANDLE file = CreateFileW(path, GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_ALWAYS,
                              FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return;
    }
    SetFilePointer(file, 0, nullptr, FILE_END);
    DWORD written = 0;
    WriteFile(file, text, static_cast<DWORD>(strlen(text)), &written, nullptr);
    WriteFile(file, "\r\n", 2, &written, nullptr);
    CloseHandle(file);
}

void writeMinidump(EXCEPTION_POINTERS *pointers) {
    if (!g_dumpFn || !pointers || !g_logDirW[0]) {
        return;
    }
    wchar_t path[kMaxPathChars] = {};
    swprintf(path, kMaxPathChars, L"%ls\\crash.dmp", g_logDirW);
    HANDLE file =
        CreateFileW(path, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (file == INVALID_HANDLE_VALUE) {
        return;
    }
    MINIDUMP_EXCEPTION_INFORMATION info;
    info.ThreadId = GetCurrentThreadId();
    info.ExceptionPointers = pointers;
    info.ClientPointers = FALSE;
    g_dumpFn(GetCurrentProcess(), GetCurrentProcessId(), file, MiniDumpNormal, &info, nullptr,
             nullptr);
    CloseHandle(file);
}

LONG WINAPI fastHubUnhandledExceptionFilter(EXCEPTION_POINTERS *pointers) {
    SYSTEMTIME now;
    GetLocalTime(&now);
    DWORD code = 0;
    const void *address = nullptr;
    if (pointers && pointers->ExceptionRecord) {
        code = pointers->ExceptionRecord->ExceptionCode;
        address = pointers->ExceptionRecord->ExceptionAddress;
    }

    char message[512] = {};
    wsprintfA(message,
              "Unhandled exception at %04d-%02d-%02d %02d:%02d:%02d code=0x%08lX address=%016I64X "
              "thread=%lu",
              now.wYear, now.wMonth, now.wDay, now.wHour, now.wMinute, now.wSecond, code,
              static_cast<unsigned long long>(reinterpret_cast<ULONG_PTR>(address)),
              GetCurrentThreadId());
    writeCrashLog(message);
    writeMinidump(pointers);
    return EXCEPTION_CONTINUE_SEARCH;
}

} // namespace

void CrashHandler::install(const QString &logDir) {
    const std::wstring wide = QDir::cleanPath(logDir).toStdWString();
    wcsncpy(g_logDirW, wide.c_str(), kMaxPathChars - 1);
    g_logDirW[kMaxPathChars - 1] = L'\0';
    QDir().mkpath(logDir);

    if (!g_dbghelp) {
        g_dbghelp = LoadLibraryW(L"dbghelp.dll");
        if (g_dbghelp) {
            g_dumpFn = reinterpret_cast<MiniDumpWriteDumpFn>(
                GetProcAddress(g_dbghelp, "MiniDumpWriteDump"));
        }
    }
    SetUnhandledExceptionFilter(fastHubUnhandledExceptionFilter);
}

} // namespace fasthub::infrastructure

#else // !Q_OS_WIN

namespace fasthub::infrastructure {

// Unix builds rely on the OS core-dump handler; no crash-hook dependency.
void CrashHandler::install(const QString &) {}

} // namespace fasthub::infrastructure

#endif
