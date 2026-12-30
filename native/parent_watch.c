/*
 * serve 模式的父进程监控原生实现。
 * POSIX：记录启动时的父进程 PID，轮询 getppid() 是否变化；
 * Windows：打开并持有父进程句柄，轮询句柄是否已收到退出信号。
 * 返回 1 表示父进程已经退出，返回 0 表示仍存活或无需监控。
 */
#if defined(_WIN32)
#include <windows.h>
#include <tlhelp32.h>

static HANDLE parent_handle = NULL;
static int initialized = 0;
static int parent_exited = 0;

/* 从进程快照中查找当前进程的父进程 PID */
static DWORD find_parent_pid(void) {
    DWORD self = GetCurrentProcessId();
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snapshot == INVALID_HANDLE_VALUE) return 0;

    PROCESSENTRY32 entry;
    entry.dwSize = sizeof(entry);
    DWORD ppid = 0;
    if (Process32First(snapshot, &entry)) {
        do {
            if (entry.th32ProcessID == self) {
                ppid = entry.th32ParentProcessID;
                break;
            }
        } while (Process32Next(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return ppid;
}

int easy_vue_parent_gone(void) {
    if (parent_exited) return 1;

    if (!initialized) {
        initialized = 1;
        DWORD ppid = find_parent_pid();
        if (ppid == 0) return 0;
        /* 持有句柄后即使 PID 被复用，等待的仍是原来的父进程对象 */
        parent_handle = OpenProcess(SYNCHRONIZE, FALSE, ppid);
        if (parent_handle == NULL && GetLastError() == ERROR_INVALID_PARAMETER) {
            /* PID 已不存在，说明父进程已退出；权限不足时无法判断，保守不退出 */
            parent_exited = 1;
            return 1;
        }
        return 0;
    }

    if (parent_handle == NULL) return 0;
    if (WaitForSingleObject(parent_handle, 0) == WAIT_OBJECT_0) {
        CloseHandle(parent_handle);
        parent_handle = NULL;
        parent_exited = 1;
        return 1;
    }
    return 0;
}
#else
#include <sys/types.h>
#include <unistd.h>

static pid_t parent_pid = 0;
static int initialized = 0;

int easy_vue_parent_gone(void) {
    if (!initialized) {
        initialized = 1;
        parent_pid = getppid();
        /* 父进程是 init 等托管进程时不监控，避免误杀常驻服务 */
        if (parent_pid <= 1) parent_pid = 0;
        return 0;
    }

    if (parent_pid == 0) return 0;
    /* POSIX 下父进程退出后子进程会被重新托管，getppid() 返回值随之变化 */
    return getppid() != parent_pid;
}
#endif
