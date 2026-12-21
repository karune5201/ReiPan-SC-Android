/* reipan_android_driver.cpp -- the Vulkan driver folder on Android.  See the
 * header. */

#include "reipan_android_driver.h"

#include <cstring>
#include <string>

#ifdef __ANDROID__

#include <SDL3/SDL.h>
#include <SDL3/SDL_system.h>
#include <jni.h>

#include <algorithm>
#include <filesystem>
#include <system_error>
#include <vector>

#include "reipan_android_storage.h"

namespace
{

/* ApplicationInfo.nativeLibraryDir: where the APK's own lib*.so live, and the
 * one directory Android lets a process dlopen from. */
std::string QueryNativeLibraryDir()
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
            type, "getApplicationInfo", "()Landroid/content/pm/ApplicationInfo;");
    if (method == nullptr)
    {
        env->ExceptionClear();
        return result;
    }

    jobject info = env->CallObjectMethod(activity, method);
    if (env->ExceptionCheck())
    {
        env->ExceptionClear();
        return result;
    }
    if (info == nullptr)
    {
        return result;
    }

    jclass info_type = env->GetObjectClass(info);
    if (info_type != nullptr)
    {
        jfieldID field = env->GetFieldID(
                info_type, "nativeLibraryDir", "Ljava/lang/String;");
        if (field != nullptr)
        {
            jstring value = static_cast<jstring>(env->GetObjectField(info, field));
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
        else
        {
            env->ExceptionClear();
        }
    }

    env->DeleteLocalRef(info);
    return result;
}

bool EndsWithSo(const std::string &name)
{
    return name.size() > 3 && name.compare(name.size() - 3, 3, ".so") == 0;
}

int WriteName(char *names, int name_stride, int index, const std::string &name)
{
    if (name_stride <= 0 || (int)name.size() >= name_stride)
    {
        return 0;
    }
    std::memcpy(names + (size_t)index * (size_t)name_stride, name.c_str(),
                name.size() + 1);
    return 1;
}

} // namespace

const char *ReiPan_AndroidDriverDir(void)
{
    static std::string dir;
    if (dir.empty())
    {
        const char *root = ReiPan_AndroidMediaRoot();
        if (root == nullptr || root[0] == '\0')
        {
            return nullptr;
        }
        dir = std::string(root) + "driver/";
        std::error_code ec;
        std::filesystem::create_directories(dir, ec);
    }
    return dir.c_str();
}

int ReiPan_AndroidDriverScan(char *names, int name_stride, int max_names)
{
    if (names == nullptr || name_stride <= 0 || max_names <= 0)
    {
        return 0;
    }
    int count = 0;

    const char *dir = ReiPan_AndroidDriverDir();
    if (dir != nullptr)
    {
        std::error_code ec;
        for (const auto &entry :
             std::filesystem::directory_iterator(dir, ec))
        {
            if (count >= max_names)
            {
                break;
            }
            if (!entry.is_regular_file(ec))
            {
                continue;
            }
            const std::string name = entry.path().filename().string();
            if (EndsWithSo(name))
            {
                count += WriteName(names, name_stride, count, name);
            }
        }
    }

    const std::string lib_dir = QueryNativeLibraryDir();
    if (!lib_dir.empty() && count < max_names)
    {
        std::error_code ec;
        for (const auto &entry :
             std::filesystem::directory_iterator(lib_dir, ec))
        {
            if (count >= max_names)
            {
                break;
            }
            if (!entry.is_regular_file(ec))
            {
                continue;
            }
            const std::string name = entry.path().filename().string();
            /* libvulkan_<driver>.so -- the system libvulkan.so itself is not a
             * driver to name. */
            if (name.size() > 10 && name.compare(0, 10, "libvulkan_") == 0 &&
                EndsWithSo(name))
            {
                count += WriteName(names, name_stride, count, name);
            }
        }
    }
    return count;
}

int ReiPan_AndroidDriverResolve(const char *name, char *out, int out_size)
{
    if (name == nullptr || name[0] == '\0' || out == nullptr || out_size <= 0)
    {
        return 0;
    }
    if (std::strchr(name, '/') != nullptr)
    {
        /* An absolute path was written out by hand. */
        SDL_strlcpy(out, name, (size_t)out_size);
        return 1;
    }
    const char *dir = ReiPan_AndroidDriverDir();
    if (dir != nullptr)
    {
        std::error_code ec;
        const std::string candidate = std::string(dir) + name;
        if (std::filesystem::is_regular_file(candidate, ec))
        {
            SDL_strlcpy(out, candidate.c_str(), (size_t)out_size);
            return 1;
        }
    }
    const std::string lib_dir = QueryNativeLibraryDir();
    if (!lib_dir.empty())
    {
        std::error_code ec;
        const std::string candidate = lib_dir + "/" + name;
        if (std::filesystem::is_regular_file(candidate, ec))
        {
            SDL_strlcpy(out, candidate.c_str(), (size_t)out_size);
            return 1;
        }
    }
    return 0;
}

#else /* !__ANDROID__ */

extern "C" {

const char *ReiPan_AndroidDriverDir(void)
{
    return nullptr;
}

int ReiPan_AndroidDriverScan(char *names, int name_stride, int max_names)
{
    (void)names;
    (void)name_stride;
    (void)max_names;
    return 0;
}

int ReiPan_AndroidDriverResolve(const char *name, char *out, int out_size)
{
    (void)name;
    (void)out;
    (void)out_size;
    return 0;
}

}

#endif /* __ANDROID__ */
