#include "proclaunch.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#ifdef _WIN32
#include <windows.h>

int pl_start(const char *const argv[], pl_process *proc)
{
    char cmd[4096] = {0};
    for (int i = 0; argv[i] != NULL; i++)
    {
        if (i > 0)
            strcat(cmd, " ");
        strcat(cmd, argv[i]);
    }

    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);

    if (!CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi))
    {
        return -1;
    }

    CloseHandle(pi.hThread);
    proc->handle = (intptr_t)pi.hProcess;
    proc->pid = (long)pi.dwProcessId;
    return 0;
}

int pl_wait(pl_process *proc, int *exit_code)
{
    WaitForSingleObject((HANDLE)proc->handle, INFINITE);
    DWORD code;
    if (!GetExitCodeProcess((HANDLE)proc->handle, &code))
        return -1;
    CloseHandle((HANDLE)proc->handle);
    *exit_code = (int)code;
    return 0;
}

int pl_poll(pl_process *proc, int *exit_code)
{
    DWORD res = WaitForSingleObject((HANDLE)proc->handle, 0);
    if (res == WAIT_TIMEOUT)
        return 0;
    if (res == WAIT_OBJECT_0)
    {
        DWORD code;
        GetExitCodeProcess((HANDLE)proc->handle, &code);
        CloseHandle((HANDLE)proc->handle);
        *exit_code = (int)code;
        return 1;
    }
    return -1;
}

#else
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <spawn.h>
#include <extern.h>
extern char **environ;

int pl_start(const char *const argv[], pl_process *proc)
{
    pid_t pid;
    int res = posix_spawnp(&pid, argv[0], NULL, NULL, (char *const *)argv, environ);

    if (res != 0)
    {
        return -1;
    }

    proc->pid = (long)pid;
    return 0;
}

int pl_wait(pl_process *proc, int *exit_code)
{
    int status;
    pid_t res;
    do
    {
        res = waitpid((pid_t)proc->pid, &status, 0);
    } while (res == -1 && errno == EINTR);

    if (res == -1)
        return -1;

    if (WIFEXITED(status))
    {
        *exit_code = WEXITSTATUS(status);
    }
    else if (WIFSIGNALED(status))
    {
        *exit_code = 128 + WTERMSIG(status);
    }
    else
    {
        *exit_code = -1;
    }
    return 0;
}

int pl_poll(pl_process *proc, int *exit_code)
{
    int status;
    pid_t res = waitpid((pid_t)proc->pid, &status, WNOHANG);
    if (res == 0)
        return 0;
    if (res == -1)
        return -1;

    if (WIFEXITED(status))
    {
        *exit_code = WEXITSTATUS(status);
    }
    else if (WIFSIGNALED(status))
    {
        *exit_code = 128 + WTERMSIG(status);
    }
    else
    {
        *exit_code = -1;
    }
    return 1;
}
#endif