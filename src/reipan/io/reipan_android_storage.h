/* reipan_android_storage.h -- where writable game data lives on Android.
 *
 * On desktop the data root is "binary/" beside the executable.  On Android
 * SDL_GetBasePath() returns an APK asset URL ("assets://"), which cannot hold
 * multi-gigabyte disc images, so the game reads its data from a real directory
 * the player can populate: the app's external media directory,
 * /storage/emulated/0/Android/media/<package>/binary.  Android/media is
 * browsable by file managers and reachable over adb push, unlike Android/data
 * on modern Android.
 *
 * The media directory is obtained from the GameActivity.getMediaStoragePath()
 * Java helper through JNI, with SDL_GetAndroidExternalStoragePath() as a
 * fallback.  Outside Android every entry point here returns nullptr / does
 * nothing, so the rest of the engine stays platform-neutral.
 */
#ifndef REIPAN_ANDROID_STORAGE_H
#define REIPAN_ANDROID_STORAGE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Directory the player drops the extracted game into (its parent holds the
 * "binary" folder this returns).  Returns a pointer to a static buffer valid
 * for the process lifetime, or nullptr when not on Android or nothing writable
 * could be found.  Trailing slash present. */
const char *ReiPan_AndroidMediaRoot(void);

/* Ensure the media root exists and, if it can, create <media>/binary so the
 * player has somewhere obvious to copy the game.  Logs the path.  Returns the
 * "binary" data directory (trailing slash) or nullptr off-Android. */
const char *ReiPan_AndroidBinaryDir(void);

#ifdef __cplusplus
}
#endif

#endif /* REIPAN_ANDROID_STORAGE_H */
