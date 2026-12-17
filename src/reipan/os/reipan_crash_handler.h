#ifndef REIPAN_CRASH_HANDLER_H
#define REIPAN_CRASH_HANDLER_H

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Install a best-effort native crash handler.  On a fatal signal (SEGV/ABRT/
 * BUS/ILL/FPE) it appends a symbolized backtrace to `<dir>/reipan_crash.log`
 * and, on Android, to logcat under the tag "ReiPanCrash".  Must be called on a
 * thread after the paths exist; `dir` is the user directory (see
 * ReiPan_PathUserDir).  Safe to call more than once.
 */
void ReiPan_CrashHandlerInstall(const char *dir);

#ifdef __cplusplus
}
#endif

#endif
