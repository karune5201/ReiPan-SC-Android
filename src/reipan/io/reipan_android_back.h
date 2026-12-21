/* reipan_android_back.h -- the Android back gesture.
 *
 * GameActivity.onBackPressed() asks the port first, through the static native
 * method nativeHandleBackButton(): the Java side is the UI thread, while all
 * of the UI state belongs to the game thread, so the press is only recorded
 * here and answered a frame later from ReiPanUi's Android block.  The answer
 * is layered, as Android expects a back press to be: close the topmost thing
 * that is open, and when nothing is, leave the app.
 *
 * Outside Android the two calls are no-ops returning 0.
 */
#ifndef REIPAN_ANDROID_BACK_H
#define REIPAN_ANDROID_BACK_H

#ifdef __cplusplus
extern "C" {
#endif

/* Called from Java (JNI) on the UI thread.  Records the press; returns 1. */
int ReiPan_AndroidBackRequest(void);

/* The game thread takes the pending press.  Returns 1 once per press. */
int ReiPan_AndroidBackTake(void);

#ifdef __cplusplus
}
#endif

#endif /* REIPAN_ANDROID_BACK_H */
