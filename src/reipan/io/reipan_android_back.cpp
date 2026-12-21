/* reipan_android_back.cpp -- the Android back gesture's one-slot mailbox. */

#include "reipan_android_back.h"

#ifdef __ANDROID__

#include <SDL3/SDL.h>
#include <jni.h>

#include <atomic>

namespace
{
/* Written from the Java UI thread, taken on the game thread. */
std::atomic<int> g_back_pending{0};
}

extern "C" int ReiPan_AndroidBackRequest(void)
{
    g_back_pending.store(1, std::memory_order_release);
    return 1;
}

extern "C" int ReiPan_AndroidBackTake(void)
{
    if (g_back_pending.exchange(0, std::memory_order_acq_rel) == 0)
    {
        return 0;
    }
    /* One press can arrive twice -- the gesture through onBackPressed() and
     * the key event SDL turns KEYCODE_BACK into.  Take it as one. */
    static Uint64 last_take = 0;
    const Uint64 now = SDL_GetTicks();
    if (last_take != 0 && now - last_take < 200)
    {
        return 0;
    }
    last_take = now;
    return 1;
}

/* GameActivity.onBackPressed():
 *
 *     if (nativeHandleBackButton()) return;
 *     super.onBackPressed();
 *
 * Always true here -- the press belongs to the game thread now and is
 * answered there (ReiPanUi's Android block).  When nothing is left to close
 * that answer is SDL_SendAndroidBackButton(), the system's own exit. */
extern "C" JNIEXPORT jboolean JNICALL
Java_org_reipan_GameActivity_nativeHandleBackButton(JNIEnv *env, jclass clazz)
{
    (void)env;
    (void)clazz;
    ReiPan_AndroidBackRequest();
    return JNI_TRUE;
}

#else /* !__ANDROID__ */

extern "C" int ReiPan_AndroidBackRequest(void)
{
    return 0;
}

extern "C" int ReiPan_AndroidBackTake(void)
{
    return 0;
}

#endif /* __ANDROID__ */
