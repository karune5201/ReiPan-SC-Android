/* reipan_android_driver.h -- a Vulkan driver the player supplies on Android.
 *
 * The system's own Vulkan driver is what SDL loads by default.  A device can
 * do better with another one (a Mesa Turnip build, a vendor driver from
 * another ROM), so the player may drop a driver shared object in the driver
 * folder beside the game data and pick it in Settings > Graphics.
 *
 * SDL takes the library from SDL_HINT_VULKAN_LIBRARY (SDL_androidvulkan.c:
 * Android_Vulkan_LoadLibrary), which has to be set before SDL_Init.  This
 * module only answers "which drivers are there" and "what path is that
 * name" -- the hint itself is set in the renderer's startup.
 *
 * Off Android every entry point returns 0 / nullptr.
 */
#ifndef REIPAN_ANDROID_DRIVER_H
#define REIPAN_ANDROID_DRIVER_H

#ifdef __cplusplus
extern "C" {
#endif

/* <media root>/driver/ -- where the player drops a .so.  Nullptr off
 * Android.  Trailing slash present. */
const char *ReiPan_AndroidDriverDir(void);

/* List the Vulkan drivers on offer: the .so files in the driver folder,
 * then the libvulkan_*.so beside the app's own native libraries.  Fills
 * `names` as `name_stride`-byte records and returns how many were written
 * (at most `max_names`). */
int ReiPan_AndroidDriverScan(char *names, int name_stride, int max_names);

/* Turn a name from that list (or an absolute path) into the path to load.
 * Writes `out`, returns 1 when found. */
int ReiPan_AndroidDriverResolve(const char *name, char *out, int out_size);

#ifdef __cplusplus
}
#endif

#endif /* REIPAN_ANDROID_DRIVER_H */
