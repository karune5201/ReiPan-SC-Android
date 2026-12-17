/* reipan_android_storage.cpp -- Android media-directory resolution.  See the
 * header for why the data root is not beside the executable here. */

#include "reipan_android_storage.h"

#include <string>

#ifdef __ANDROID__

#include <SDL3/SDL.h>
#include <SDL3/SDL_system.h>
#include <jni.h>

#include <filesystem>
#include <system_error>

namespace
{

/* Call GameActivity.getMediaStoragePath() and copy its String result.  Returns
 * an empty string when the activity, method or result is unavailable. */
std::string QueryMediaPathFromActivity()
{
    std::string result;

    JNIEnv *env = static_cast<JNIEnv *>(SDL_GetAndroidJNIEnv());
    jobject activity = static_cast<jobject>(SDL_GetAndroidActivity());
    if (env == nullptr || activity == nullptr)
    {
        return result;
    }

    jclass type = env->GetObjectClass(activity);
    if (type == nullptr)
    {
        return result;
    }

    jmethodID method = env->GetMethodID(
            type, "getMediaStoragePath", "()Ljava/lang/String;");
    if (method != nullptr)
    {
        jstring value = static_cast<jstring>(
                env->CallObjectMethod(activity, method));
        if (env->ExceptionCheck())
        {
            env->ExceptionClear();
        }
        else if (value != nullptr)
        {
            const char *chars = env->GetStringUTFChars(value, nullptr);
            if (chars != nullptr)
            {
                result = chars;
                env->ReleaseStringUTFChars(value, chars);
            }
            env->DeleteLocalRef(value);
        }
    }
    if (env->ExceptionCheck())
    {
        env->ExceptionClear();
    }

    env->DeleteLocalRef(type);
    env->DeleteLocalRef(activity);
    return result;
}

std::string WithTrailingSlash(std::string path)
{
    if (path.empty())
    {
        return path;
    }
    for (char &ch : path)
    {
        if (ch == '\\')
        {
            ch = '/';
        }
    }
    while (path.size() > 1 && path.back() == '/')
    {
        path.pop_back();
    }
    if (path.back() != '/')
    {
        path += '/';
    }
    return path;
}

const std::string &MediaRoot()
{
    static const std::string dir = [] {
        std::string root = QueryMediaPathFromActivity();
        if (root.empty())
        {
            const char *fallback = SDL_GetAndroidExternalStoragePath();
            if (fallback != nullptr && fallback[0] != '\0')
            {
                root = fallback;
            }
        }
        if (root.empty())
        {
            const char *internal = SDL_GetAndroidInternalStoragePath();
            if (internal != nullptr && internal[0] != '\0')
            {
                root = internal;
            }
        }
        if (root.empty())
        {
            SDL_Log("ReiPan android: no writable media directory could be "
                    "resolved; the game data cannot be located");
            return std::string();
        }
        SDL_Log("ReiPan android: media  = %s", root.c_str());
        return WithTrailingSlash(root);
    }();
    return dir;
}

} // namespace

extern "C" const char *ReiPan_AndroidMediaRoot(void)
{
    const std::string &root = MediaRoot();
    return root.empty() ? nullptr : root.c_str();
}

extern "C" const char *ReiPan_AndroidBinaryDir(void)
{
    static const std::string dir = [] {
        const std::string &root = MediaRoot();
        if (root.empty())
        {
            return std::string();
        }
        const std::string binary = root + "binary/";
        std::error_code ec;
        std::filesystem::create_directories(binary, ec);
        if (ec)
        {
            SDL_Log("ReiPan android: could not create %s (%s); create it and "
                    "copy the extracted game there",
                    binary.c_str(), ec.message().c_str());
        }
        else
        {
            SDL_Log("ReiPan android: data   = %s  (copy the extracted Japanese "
                    "game files here)", binary.c_str());
        }
        return binary;
    }();
    return dir.empty() ? nullptr : dir.c_str();
}

#else

extern "C" const char *ReiPan_AndroidMediaRoot(void) { return nullptr; }
extern "C" const char *ReiPan_AndroidBinaryDir(void) { return nullptr; }

#endif /* __ANDROID__ */
