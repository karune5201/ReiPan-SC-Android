#include "reipan_crash_handler.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <csignal>
#include <cstdlib>
#include <unistd.h>
#include <fcntl.h>
#include <dlfcn.h>
#include <unwind.h>

#ifdef __ANDROID__
#include <android/log.h>
#define CRASH_LOGI(...) __android_log_print(ANDROID_LOG_ERROR, "ReiPanCrash", __VA_ARGS__)
#else
#define CRASH_LOGI(...) ((void)0)
#endif

namespace
{
char g_crash_path[512] = {0};
char g_alt_stack[64 * 1024];

void WriteStr(int fd, const char *s)
{
    if (fd < 0 || s == nullptr)
    {
        return;
    }
    size_t n = std::strlen(s);
    ssize_t off = 0;
    while (off < (ssize_t)n)
    {
        ssize_t w = ::write(fd, s + off, n - (size_t)off);
        if (w <= 0)
        {
            break;
        }
        off += w;
    }
    CRASH_LOGI("%s", s);
}

struct UnwindState
{
    void **cur;
    void **end;
};

_Unwind_Reason_Code UnwindCb(struct _Unwind_Context *ctx, void *arg)
{
    UnwindState *st = static_cast<UnwindState *>(arg);
    uintptr_t ip = (uintptr_t)_Unwind_GetIP(ctx);
    if (ip != 0)
    {
        if (st->cur < st->end)
        {
            *st->cur++ = reinterpret_cast<void *>(ip);
        }
    }
    return _URC_NO_REASON;
}

void CrashHandler(int sig, siginfo_t *info, void * /*uctx*/)
{
    int fd = g_crash_path[0] ? ::open(g_crash_path, O_WRONLY | O_CREAT | O_APPEND, 0600) : -1;

    char line[256];
    std::snprintf(line, sizeof(line), "\n==== Native crash: signal %d (%s) at %p ====\n",
                  sig, strsignal(sig), info ? info->si_addr : nullptr);
    WriteStr(fd, line);

    void *frames[96];
    UnwindState st{frames, frames + (sizeof(frames) / sizeof(frames[0]))};
    _Unwind_Backtrace(UnwindCb, &st);
    int count = (int)(st.cur - frames);
    std::snprintf(line, sizeof(line), "Backtrace (%d frames):\n", count);
    WriteStr(fd, line);

    for (int i = 0; i < count; ++i)
    {
        Dl_info dl;
        if (dladdr(frames[i], &dl) && dl.dli_sname != nullptr)
        {
            std::snprintf(line, sizeof(line), "  #%02d %p  %s + 0x%lx  (%s)\n", i, frames[i],
                          dl.dli_sname,
                          (unsigned long)((uintptr_t)frames[i] - (uintptr_t)dl.dli_saddr),
                          dl.dli_fname ? dl.dli_fname : "?");
        }
        else
        {
            std::snprintf(line, sizeof(line), "  #%02d %p  %s\n", i, frames[i],
                          (dl.dli_fname != nullptr) ? dl.dli_fname : "(unknown)");
        }
        WriteStr(fd, line);
    }
    WriteStr(fd, "==== end crash report ====\n");
    if (fd >= 0)
    {
        ::close(fd);
    }

    /* Restore the default disposition and re-raise so the system can record its
     * own tombstone; flushing handlers never return otherwise. */
    ::signal(sig, SIG_DFL);
    ::raise(sig);
}
} // namespace

extern "C" void ReiPan_CrashHandlerInstall(const char *dir)
{
    if (dir != nullptr && dir[0] != '\0')
    {
        std::snprintf(g_crash_path, sizeof(g_crash_path), "%s%sreipan_crash.log", dir,
                      (dir[std::strlen(dir) - 1] == '/') ? "" : "/");
    }

    /* Separate stack so a stack-overflow SIGSEGV can still run the handler. */
    stack_t ss;
    std::memset(&ss, 0, sizeof(ss));
    ss.ss_sp = g_alt_stack;
    ss.ss_size = sizeof(g_alt_stack);
    ss.ss_flags = 0;
    sigaltstack(&ss, nullptr);

    struct sigaction sa;
    std::memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = CrashHandler;
    sa.sa_flags = SA_SIGINFO | SA_ONSTACK;
    sigemptyset(&sa.sa_mask);

    const int sigs[] = {SIGSEGV, SIGABRT, SIGBUS, SIGILL, SIGFPE};
    for (int s : sigs)
    {
        sigaction(s, &sa, nullptr);
    }
}
