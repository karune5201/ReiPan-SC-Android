if(NOT ANDROID)
    return()
endif()

option(REIPAN_ANDROID_APK
        "Create a debug-signed Android APK target named ReiPan-apk."
        ON)

set(REIPAN_ANDROID_PACKAGE "pachisot.reipan"
        CACHE STRING "Android application package name.")
set(REIPAN_ANDROID_LABEL "零 刺青之声"
        CACHE STRING "Android launcher label.")
set(REIPAN_ANDROID_VERSION_CODE "1"
        CACHE STRING "Android application versionCode.")
set(REIPAN_ANDROID_VERSION_NAME "${REIPAN_RELEASE_VERSION}"
        CACHE STRING "Android application versionName.")
set(REIPAN_ANDROID_MIN_SDK "21"
        CACHE STRING "Android minimum SDK version.")
set(REIPAN_ANDROID_TARGET_SDK "35"
        CACHE STRING "Android target SDK version.")

if(NOT REIPAN_ANDROID_APK)
    return()
endif()

if(NOT sdl3_SOURCE_DIR)
    message(FATAL_ERROR
            "REIPAN_ANDROID_APK requires SDL3 to be provided by cmake/sdl3.cmake.")
endif()

if(NOT TARGET SDL3::SDL3-shared)
    message(FATAL_ERROR
            "REIPAN_ANDROID_APK requires the shared SDL3 Android library.")
endif()

list(APPEND CMAKE_MODULE_PATH "${sdl3_SOURCE_DIR}/cmake/android")

if(NOT SDL_ANDROID_HOME)
    if(DEFINED ENV{ANDROID_HOME})
        set(SDL_ANDROID_HOME "$ENV{ANDROID_HOME}")
    elseif(DEFINED ENV{ANDROID_SDK_ROOT})
        set(SDL_ANDROID_HOME "$ENV{ANDROID_SDK_ROOT}")
    endif()
endif()
file(TO_CMAKE_PATH "${SDL_ANDROID_HOME}" SDL_ANDROID_HOME)

if(NOT SDL_ANDROID_HOME OR NOT IS_DIRECTORY "${SDL_ANDROID_HOME}")
    message(FATAL_ERROR
            "Android APK packaging requires SDL_ANDROID_HOME or ANDROID_HOME.")
endif()

if(NOT SDL_ANDROID_BUILD_TOOLS_ROOT
        OR NOT IS_DIRECTORY "${SDL_ANDROID_BUILD_TOOLS_ROOT}")
    file(GLOB REIPAN_ANDROID_BUILD_TOOL_DIRS
            LIST_DIRECTORIES TRUE
            "${SDL_ANDROID_HOME}/build-tools/*")
    if(NOT REIPAN_ANDROID_BUILD_TOOL_DIRS)
        message(FATAL_ERROR
                "No Android build-tools found under ${SDL_ANDROID_HOME}/build-tools.")
    endif()
    list(SORT REIPAN_ANDROID_BUILD_TOOL_DIRS
            COMPARE NATURAL
            ORDER DESCENDING)
    list(GET REIPAN_ANDROID_BUILD_TOOL_DIRS 0 SDL_ANDROID_BUILD_TOOLS_ROOT)
endif()

if(NOT SDL_ANDROID_PLATFORM_ANDROID_JAR
        OR NOT EXISTS "${SDL_ANDROID_PLATFORM_ANDROID_JAR}")
    set(REIPAN_ANDROID_PLATFORM_JAR
            "${SDL_ANDROID_HOME}/platforms/android-${REIPAN_ANDROID_TARGET_SDK}/android.jar")
    if(EXISTS "${REIPAN_ANDROID_PLATFORM_JAR}")
        set(SDL_ANDROID_PLATFORM_ANDROID_JAR
                "${REIPAN_ANDROID_PLATFORM_JAR}")
    else()
        file(GLOB REIPAN_ANDROID_PLATFORM_JARS
                "${SDL_ANDROID_HOME}/platforms/android-*/android.jar")
        if(NOT REIPAN_ANDROID_PLATFORM_JARS)
            message(FATAL_ERROR
                    "No Android platform android.jar found under ${SDL_ANDROID_HOME}/platforms.")
        endif()
        list(SORT REIPAN_ANDROID_PLATFORM_JARS
                COMPARE NATURAL
                ORDER DESCENDING)
        list(GET REIPAN_ANDROID_PLATFORM_JARS 0
                SDL_ANDROID_PLATFORM_ANDROID_JAR)
    endif()
endif()

foreach(tool_var AAPT2_BIN APKSIGNER_BIN D8_BIN ZIPALIGN_BIN
                 Java_JAVAC_EXECUTABLE Java_JAR_EXECUTABLE
                 KEYTOOL_BIN ZIP_BIN ADB_BIN)
    if(DEFINED ${tool_var}
            AND ${tool_var}
            AND NOT EXISTS "${${tool_var}}")
        unset(${tool_var} CACHE)
        unset(${tool_var})
    endif()
endforeach()

foreach(java_tool_var Java_JAVAC_EXECUTABLE Java_JAR_EXECUTABLE KEYTOOL_BIN)
    if(DEFINED ${java_tool_var} AND ${java_tool_var})
        file(TO_CMAKE_PATH "${${java_tool_var}}"
                REIPAN_ANDROID_JAVA_TOOL_PATH)
        string(FIND "${REIPAN_ANDROID_JAVA_TOOL_PATH}"
                "Common Files/Oracle/Java/javapath"
                REIPAN_ANDROID_JAVA_SHIM_POS)
        if(NOT REIPAN_ANDROID_JAVA_SHIM_POS EQUAL -1)
            unset(${java_tool_var} CACHE)
            unset(${java_tool_var})
        endif()
    endif()
endforeach()

find_program(AAPT2_BIN
        NAMES aapt2 aapt2.exe
        PATHS "${SDL_ANDROID_BUILD_TOOLS_ROOT}"
        NO_DEFAULT_PATH)
find_program(APKSIGNER_BIN
        NAMES apksigner apksigner.bat
        PATHS "${SDL_ANDROID_BUILD_TOOLS_ROOT}"
        NO_DEFAULT_PATH)
find_program(D8_BIN
        NAMES d8 d8.bat
        PATHS "${SDL_ANDROID_BUILD_TOOLS_ROOT}"
        NO_DEFAULT_PATH)
find_program(ZIPALIGN_BIN
        NAMES zipalign zipalign.exe
        PATHS "${SDL_ANDROID_BUILD_TOOLS_ROOT}"
        NO_DEFAULT_PATH)
find_program(ADB_BIN
        NAMES adb adb.exe
        PATHS "${SDL_ANDROID_HOME}/platform-tools"
        NO_DEFAULT_PATH)

find_program(Java_JAVAC_EXECUTABLE
        NAMES javac javac.exe
        PATHS
            "C:/Program Files/Android/Android Studio/jbr/bin"
            "$ENV{JAVA_HOME}/bin"
        NO_DEFAULT_PATH)
find_program(Java_JAVAC_EXECUTABLE
        NAMES javac javac.exe)
find_program(Java_JAR_EXECUTABLE
        NAMES jar jar.exe
        PATHS
            "C:/Program Files/Android/Android Studio/jbr/bin"
            "$ENV{JAVA_HOME}/bin"
        NO_DEFAULT_PATH)
find_program(Java_JAR_EXECUTABLE
        NAMES jar jar.exe)
find_program(KEYTOOL_BIN
        NAMES keytool keytool.exe
        PATHS
            "C:/Program Files/Android/Android Studio/jbr/bin"
            "$ENV{JAVA_HOME}/bin"
        NO_DEFAULT_PATH)
find_program(KEYTOOL_BIN
        NAMES keytool keytool.exe)
find_program(ZIP_BIN
        NAMES zip zip.exe
        PATHS
            "C:/msys64/usr/bin"
            "C:/cygwin64/bin"
            "C:/Program Files/Git/usr/bin"
        NO_DEFAULT_PATH)
find_program(ZIP_BIN
        NAMES zip zip.exe)

foreach(tool AAPT2_BIN APKSIGNER_BIN D8_BIN ZIPALIGN_BIN
             Java_JAVAC_EXECUTABLE Java_JAR_EXECUTABLE KEYTOOL_BIN ZIP_BIN)
    if(NOT ${tool} OR NOT EXISTS "${${tool}}")
        message(FATAL_ERROR "Required Android packaging tool not found: ${tool}")
    endif()
endforeach()

function(reipan_import_android_tool target path)
    if(NOT TARGET ${target})
        add_executable(${target} IMPORTED)
        set_property(TARGET ${target} PROPERTY IMPORTED_LOCATION "${path}")
    endif()
endfunction()

reipan_import_android_tool(SdlAndroid::aapt2 "${AAPT2_BIN}")
reipan_import_android_tool(SdlAndroid::apksigner "${APKSIGNER_BIN}")
reipan_import_android_tool(SdlAndroid::d8 "${D8_BIN}")
reipan_import_android_tool(SdlAndroid::zipalign "${ZIPALIGN_BIN}")
reipan_import_android_tool(SdlAndroid::keytool "${KEYTOOL_BIN}")
reipan_import_android_tool(SdlAndroid::zip "${ZIP_BIN}")
if(ADB_BIN)
    reipan_import_android_tool(SdlAndroid::adb "${ADB_BIN}")
endif()

include(SdlAndroidFunctions)

set(REIPAN_ANDROID_GENERATED_DIR "${CMAKE_BINARY_DIR}/android")
set(REIPAN_ANDROID_INTERMEDIATES_DIR "${CMAKE_BINARY_DIR}/intermediates")
set(REIPAN_ANDROID_APK_WORK_DIR
        "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/ReiPan-unaligned-apk.dir")
file(MAKE_DIRECTORY
        "${REIPAN_ANDROID_GENERATED_DIR}"
        "${REIPAN_ANDROID_INTERMEDIATES_DIR}"
        "${REIPAN_ANDROID_APK_WORK_DIR}")

set(REIPAN_ANDROID_MANIFEST
        "${REIPAN_ANDROID_GENERATED_DIR}/AndroidManifest.xml")
configure_file(
        "${CMAKE_SOURCE_DIR}/android/AndroidManifest.xml.in"
        "${REIPAN_ANDROID_MANIFEST}"
        @ONLY)

set(REIPAN_ANDROID_ICON_RESOURCE
        "${REIPAN_ANDROID_GENERATED_DIR}/res/drawable/reipan.png")
set(REIPAN_ANDROID_ICON_FLAT
        "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/ReiPan-apk-res.dir/drawable_reipan.png.flat")
set(REIPAN_ANDROID_ICON_AAPT2_INPUT "android/res/drawable/reipan.png")
if(CMAKE_HOST_WIN32)
    string(REPLACE "/" "\\" REIPAN_ANDROID_ICON_AAPT2_INPUT
            "${REIPAN_ANDROID_ICON_AAPT2_INPUT}")
endif()
add_custom_command(
        OUTPUT "${REIPAN_ANDROID_ICON_RESOURCE}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory
                "${REIPAN_ANDROID_GENERATED_DIR}/res/drawable"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CMAKE_SOURCE_DIR}/resources/reipan.png"
                "${REIPAN_ANDROID_ICON_RESOURCE}"
        DEPENDS "${CMAKE_SOURCE_DIR}/resources/reipan.png"
        VERBATIM)
add_custom_command(
        OUTPUT "${REIPAN_ANDROID_ICON_FLAT}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory
                "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/ReiPan-apk-res.dir"
        COMMAND SdlAndroid::aapt2 compile
                -o "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/ReiPan-apk-res.dir"
                "${REIPAN_ANDROID_ICON_AAPT2_INPUT}"
        DEPENDS "${REIPAN_ANDROID_ICON_RESOURCE}"
        WORKING_DIRECTORY "${CMAKE_BINARY_DIR}"
        VERBATIM)
add_custom_target(ReiPan-apk-res
        DEPENDS "${REIPAN_ANDROID_ICON_FLAT}")
set_property(TARGET ReiPan-apk-res PROPERTY OUTPUTS
        "${REIPAN_ANDROID_ICON_FLAT}")
set_property(TARGET ReiPan-apk-res PROPERTY SOURCES
        "${REIPAN_ANDROID_ICON_RESOURCE}")

if(TARGET SDL3::Jar)
    set(REIPAN_ANDROID_SDL_JAR "$<TARGET_PROPERTY:SDL3::Jar,JAR_FILE>")
    set(REIPAN_ANDROID_SDL_JAR_DEPENDS "${REIPAN_ANDROID_SDL_JAR}")
else()
    set(REIPAN_ANDROID_SDL_JAVA_ROOT
            "${sdl3_SOURCE_DIR}/android-project/app/src/main/java")
    file(GLOB REIPAN_ANDROID_SDL_JAVA_SOURCES
            "${REIPAN_ANDROID_SDL_JAVA_ROOT}/org/libsdl/app/*.java")
    set(REIPAN_ANDROID_SDL_JAVA_CLASSES
            "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/ReiPan-SDL3-jar.dir/classes")
    set(REIPAN_ANDROID_SDL_JAR
            "${CMAKE_BINARY_DIR}/android/SDL3.jar")

    add_custom_command(
            OUTPUT "${REIPAN_ANDROID_SDL_JAR}"
            COMMAND "${CMAKE_COMMAND}" -E remove_directory
                    "${REIPAN_ANDROID_SDL_JAVA_CLASSES}"
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                    "${REIPAN_ANDROID_SDL_JAVA_CLASSES}"
            COMMAND "${Java_JAVAC_EXECUTABLE}"
                    -source 1.8
                    -target 1.8
                    -encoding utf-8
                    -bootclasspath "${SDL_ANDROID_PLATFORM_ANDROID_JAR}"
                    -cp "${SDL_ANDROID_PLATFORM_ANDROID_JAR}"
                    -d "${REIPAN_ANDROID_SDL_JAVA_CLASSES}"
                    ${REIPAN_ANDROID_SDL_JAVA_SOURCES}
            COMMAND "${Java_JAR_EXECUTABLE}" cf
                    "${REIPAN_ANDROID_SDL_JAR}"
                    -C "${REIPAN_ANDROID_SDL_JAVA_CLASSES}" .
            DEPENDS ${REIPAN_ANDROID_SDL_JAVA_SOURCES}
            VERBATIM)
    add_custom_target(ReiPan-SDL3-jar
            DEPENDS "${REIPAN_ANDROID_SDL_JAR}")
    set(REIPAN_ANDROID_SDL_JAR_DEPENDS ReiPan-SDL3-jar)
endif()

# Unified signing key: a fixed keystore committed to the repo so that every
# build (local and CI) is signed with the SAME certificate. New APKs then
# install over older installs without needing an uninstall first. Override with
# -DREIPAN_ANDROID_KEYSTORE=/path/to/your.keystore. The store/key password is
# "android" (that is what SdlAndroidFunctions' sdl_apk_sign passes).
set(REIPAN_ANDROID_KEYSTORE "${CMAKE_SOURCE_DIR}/android/reipan-debug.keystore"
        CACHE FILEPATH "APK signing keystore (store/key password: android)")
set(REIPAN_ANDROID_DEBUG_KEYSTORE "${REIPAN_ANDROID_KEYSTORE}")
if(NOT EXISTS "${REIPAN_ANDROID_KEYSTORE}")
    message(FATAL_ERROR "APK signing keystore not found: ${REIPAN_ANDROID_KEYSTORE}")
endif()
add_custom_target(ReiPan-debug-keystore
        DEPENDS "${REIPAN_ANDROID_KEYSTORE}")
set_property(TARGET ReiPan-debug-keystore PROPERTY OUTPUT
        "${REIPAN_ANDROID_KEYSTORE}")

sdl_android_link_resources(ReiPan-apk-linked
        MANIFEST "${REIPAN_ANDROID_MANIFEST}"
        PACKAGE "${REIPAN_ANDROID_PACKAGE}"
        MIN_SDK_VERSION "${REIPAN_ANDROID_MIN_SDK}"
        TARGET_SDK_VERSION "${REIPAN_ANDROID_TARGET_SDK}"
        RES_TARGETS ReiPan-apk-res
)

file(GLOB REIPAN_ANDROID_APP_JAVA_SOURCES CONFIGURE_DEPENDS
        "${CMAKE_SOURCE_DIR}/android/java/org/reipan/*.java")
set(REIPAN_ANDROID_APP_CLASSES "${CMAKE_BINARY_DIR}/android/app-classes")
set(REIPAN_ANDROID_APP_JAR "${CMAKE_BINARY_DIR}/android/ReiPan.jar")
add_custom_command(
        OUTPUT "${REIPAN_ANDROID_APP_JAR}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${REIPAN_ANDROID_APP_CLASSES}"
        COMMAND "${Java_JAVAC_EXECUTABLE}" -source 1.8 -target 1.8
                -encoding utf-8 -bootclasspath "${SDL_ANDROID_PLATFORM_ANDROID_JAR}"
                -cp "${REIPAN_ANDROID_SDL_JAR}"
                -d "${REIPAN_ANDROID_APP_CLASSES}" ${REIPAN_ANDROID_APP_JAVA_SOURCES}
        COMMAND "${Java_JAR_EXECUTABLE}" cf "${REIPAN_ANDROID_APP_JAR}"
                -C "${REIPAN_ANDROID_APP_CLASSES}" .
        DEPENDS ${REIPAN_ANDROID_APP_JAVA_SOURCES} ${REIPAN_ANDROID_SDL_JAR_DEPENDS}
        VERBATIM)

set(REIPAN_ANDROID_DEX_DIR
        "${CMAKE_CURRENT_BINARY_DIR}/CMakeFiles/ReiPan-dex.dir")
set(REIPAN_ANDROID_CLASSES_DEX
        "${REIPAN_ANDROID_DEX_DIR}/classes.dex")
file(MAKE_DIRECTORY "${REIPAN_ANDROID_DEX_DIR}")

add_custom_command(
        OUTPUT "${REIPAN_ANDROID_CLASSES_DEX}"
        COMMAND "${CMAKE_COMMAND}" -E remove_directory
                "${REIPAN_ANDROID_DEX_DIR}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory
                "${REIPAN_ANDROID_DEX_DIR}"
        COMMAND "${D8_BIN}"
                "${REIPAN_ANDROID_SDL_JAR}"
                "${REIPAN_ANDROID_APP_JAR}"
                --lib "${SDL_ANDROID_PLATFORM_ANDROID_JAR}"
                --output "${REIPAN_ANDROID_DEX_DIR}"
        DEPENDS ${REIPAN_ANDROID_SDL_JAR_DEPENDS} "${REIPAN_ANDROID_APP_JAR}"
        VERBATIM)
add_custom_target(ReiPan-dex DEPENDS "${REIPAN_ANDROID_CLASSES_DEX}")
set_property(TARGET ReiPan-dex PROPERTY OUTPUT
        "${REIPAN_ANDROID_CLASSES_DEX}")

set(REIPAN_ANDROID_UNALIGNED_APK
        "${REIPAN_ANDROID_INTERMEDIATES_DIR}/ReiPan-unaligned.apk")

# The shared C++ runtime (libc++_shared.so) is an NDK file, not a build target,
# so nothing we build produces it. It becomes a load-time dependency in two ways:
#   1. ANDROID_STL=c++_shared makes our own libraries (libmain.so, libSDL3.so)
#      carry a DT_NEEDED on libc++_shared.so.
#   2. A prebuilt third-party library we package can carry that DT_NEEDED even
#      when our own code is built with c++_static -- the prebuilt FFmpeg
#      libffmpeg.so is built against c++_shared and needs it.
# Either way, if libc++_shared.so is not packaged the loader fails on launch with
# "library libc++_shared.so not found" and the app crashes. Gradle bundles it
# automatically -- this hand-rolled packaging must do the same.
set(REIPAN_ANDROID_STL_TYPE "${ANDROID_STL}")
if(NOT REIPAN_ANDROID_STL_TYPE)
    set(REIPAN_ANDROID_STL_TYPE "${CMAKE_ANDROID_STL_TYPE}")
endif()

set(REIPAN_ANDROID_NEEDS_LIBCXX_SHARED FALSE)
if(REIPAN_ANDROID_STL_TYPE STREQUAL "c++_shared")
    set(REIPAN_ANDROID_NEEDS_LIBCXX_SHARED TRUE)
endif()

# Scan the prebuilt shared libraries we package for a DT_NEEDED on
# libc++_shared.so. This catches third-party libs (e.g. FFmpeg) that pull in the
# shared runtime regardless of our own ANDROID_STL setting.
if(NOT REIPAN_ANDROID_NEEDS_LIBCXX_SHARED)
    if(CMAKE_READELF AND EXISTS "${CMAKE_READELF}")
        set(REIPAN_ANDROID_READELF "${CMAKE_READELF}")
    else()
        find_program(REIPAN_ANDROID_READELF_BIN
                NAMES llvm-readelf llvm-readelf.exe
                PATHS "${ANDROID_TOOLCHAIN_ROOT}/bin"
                NO_DEFAULT_PATH)
        find_program(REIPAN_ANDROID_READELF_BIN
                NAMES llvm-readelf llvm-readelf.exe)
        set(REIPAN_ANDROID_READELF "${REIPAN_ANDROID_READELF_BIN}")
    endif()

    set(REIPAN_ANDROID_PREBUILT_LIBS)
    foreach(prebuilt_lib_target IN LISTS REIPAN_ANDROID_SHARED_LIB_TARGETS)
        if(TARGET ${prebuilt_lib_target})
            get_target_property(prebuilt_lib_is_imported
                    ${prebuilt_lib_target} IMPORTED)
            get_target_property(prebuilt_lib_location
                    ${prebuilt_lib_target} IMPORTED_LOCATION)
            if(prebuilt_lib_is_imported
                    AND prebuilt_lib_location
                    AND EXISTS "${prebuilt_lib_location}")
                list(APPEND REIPAN_ANDROID_PREBUILT_LIBS
                        "${prebuilt_lib_location}")
            endif()
        endif()
    endforeach()
    list(REMOVE_DUPLICATES REIPAN_ANDROID_PREBUILT_LIBS)

    foreach(prebuilt_lib IN LISTS REIPAN_ANDROID_PREBUILT_LIBS)
        if(REIPAN_ANDROID_READELF)
            execute_process(
                    COMMAND "${REIPAN_ANDROID_READELF}" -d "${prebuilt_lib}"
                    OUTPUT_VARIABLE REIPAN_ANDROID_READELF_OUT
                    ERROR_QUIET)
            if(REIPAN_ANDROID_READELF_OUT MATCHES "libc\\+\\+_shared\\.so")
                set(REIPAN_ANDROID_NEEDS_LIBCXX_SHARED TRUE)
                break()
            endif()
        else()
            # No readelf available to inspect the prebuilt library: bundle the
            # shared runtime defensively so a c++_shared prebuilt cannot crash
            # the app at load.
            set(REIPAN_ANDROID_NEEDS_LIBCXX_SHARED TRUE)
            break()
        endif()
    endforeach()
endif()

set(REIPAN_ANDROID_LIBCXX_SHARED "")
if(REIPAN_ANDROID_NEEDS_LIBCXX_SHARED)
    if(ANDROID_ABI STREQUAL "arm64-v8a")
        set(REIPAN_ANDROID_LIBCXX_TRIPLE "aarch64-linux-android")
    elseif(ANDROID_ABI STREQUAL "armeabi-v7a")
        set(REIPAN_ANDROID_LIBCXX_TRIPLE "arm-linux-androideabi")
    elseif(ANDROID_ABI STREQUAL "x86_64")
        set(REIPAN_ANDROID_LIBCXX_TRIPLE "x86_64-linux-android")
    elseif(ANDROID_ABI STREQUAL "x86")
        set(REIPAN_ANDROID_LIBCXX_TRIPLE "i686-linux-android")
    elseif(ANDROID_ABI STREQUAL "riscv64")
        set(REIPAN_ANDROID_LIBCXX_TRIPLE "riscv64-linux-android")
    else()
        set(REIPAN_ANDROID_LIBCXX_TRIPLE "${CMAKE_ANDROID_ARCH_TRIPLE}")
    endif()

    foreach(libcxx_candidate
            "${CMAKE_SYSROOT}/usr/lib/${REIPAN_ANDROID_LIBCXX_TRIPLE}/libc++_shared.so"
            "${ANDROID_TOOLCHAIN_ROOT}/sysroot/usr/lib/${REIPAN_ANDROID_LIBCXX_TRIPLE}/libc++_shared.so"
            "${ANDROID_NDK}/toolchains/llvm/prebuilt/${ANDROID_HOST_TAG}/sysroot/usr/lib/${REIPAN_ANDROID_LIBCXX_TRIPLE}/libc++_shared.so"
            "${CMAKE_ANDROID_NDK}/toolchains/llvm/prebuilt/${ANDROID_HOST_TAG}/sysroot/usr/lib/${REIPAN_ANDROID_LIBCXX_TRIPLE}/libc++_shared.so")
        if(libcxx_candidate AND EXISTS "${libcxx_candidate}")
            set(REIPAN_ANDROID_LIBCXX_SHARED "${libcxx_candidate}")
            break()
        endif()
    endforeach()

    if(NOT REIPAN_ANDROID_LIBCXX_SHARED)
        file(GLOB_RECURSE REIPAN_ANDROID_LIBCXX_GLOB
                "${ANDROID_NDK}/toolchains/llvm/prebuilt/*/sysroot/usr/lib/${REIPAN_ANDROID_LIBCXX_TRIPLE}/libc++_shared.so"
                "${CMAKE_ANDROID_NDK}/toolchains/llvm/prebuilt/*/sysroot/usr/lib/${REIPAN_ANDROID_LIBCXX_TRIPLE}/libc++_shared.so")
        if(REIPAN_ANDROID_LIBCXX_GLOB)
            list(GET REIPAN_ANDROID_LIBCXX_GLOB 0 REIPAN_ANDROID_LIBCXX_SHARED)
        endif()
    endif()

    if(NOT REIPAN_ANDROID_LIBCXX_SHARED)
        message(FATAL_ERROR
                "A packaged library needs libc++_shared.so but it was not found "
                "for ${ANDROID_ABI} (triple ${REIPAN_ANDROID_LIBCXX_TRIPLE}). "
                "Looked under the NDK toolchain sysroot. Check your NDK "
                "installation or set ANDROID_TOOLCHAIN_ROOT.")
    endif()

    message(STATUS
            "Bundling Android C++ runtime into APK: "
            "${REIPAN_ANDROID_LIBCXX_SHARED}")
endif()

set(REIPAN_ANDROID_EXTRA_LIB_COMMANDS)
set(REIPAN_ANDROID_EXTRA_LIB_DEPENDS)
foreach(android_shared_lib IN LISTS REIPAN_ANDROID_SHARED_LIB_TARGETS)
    list(APPEND REIPAN_ANDROID_EXTRA_LIB_COMMANDS
            COMMAND "${CMAKE_COMMAND}" -E copy
                    "$<TARGET_FILE:${android_shared_lib}>"
                    "lib/${ANDROID_ABI}/$<TARGET_FILE_NAME:${android_shared_lib}>"
            COMMAND "${ZIP_BIN}" -u -q
                    "${REIPAN_ANDROID_UNALIGNED_APK}"
                    "lib/${ANDROID_ABI}/$<TARGET_FILE_NAME:${android_shared_lib}>")
    list(APPEND REIPAN_ANDROID_EXTRA_LIB_DEPENDS "${android_shared_lib}")
endforeach()

if(REIPAN_ANDROID_LIBCXX_SHARED)
    list(APPEND REIPAN_ANDROID_EXTRA_LIB_COMMANDS
            COMMAND "${CMAKE_COMMAND}" -E copy
                    "${REIPAN_ANDROID_LIBCXX_SHARED}"
                    "lib/${ANDROID_ABI}/libc++_shared.so"
            COMMAND "${ZIP_BIN}" -u -q
                    "${REIPAN_ANDROID_UNALIGNED_APK}"
                    "lib/${ANDROID_ABI}/libc++_shared.so")
endif()

# Optional: a Vulkan driver shared object (e.g. a Mesa Turnip build) to package
# beside the app's own native libraries.  Settings > Graphics lists it as a
# Vulkan driver choice; the system driver stays the default.  The player can
# also drop a driver in the media driver folder without rebuilding.
set(REIPAN_ANDROID_VULKAN_DRIVER "" CACHE FILEPATH
        "Android: a libvulkan_*.so driver to package into the APK (empty = none)")
if(REIPAN_ANDROID_VULKAN_DRIVER)
    get_filename_component(_reipan_vulkan_driver_name
            "${REIPAN_ANDROID_VULKAN_DRIVER}" NAME)
    list(APPEND REIPAN_ANDROID_EXTRA_LIB_COMMANDS
            COMMAND "${CMAKE_COMMAND}" -E copy
                    "${REIPAN_ANDROID_VULKAN_DRIVER}"
                    "lib/${ANDROID_ABI}/${_reipan_vulkan_driver_name}"
            COMMAND "${ZIP_BIN}" -u -q
                    "${REIPAN_ANDROID_UNALIGNED_APK}"
                    "lib/${ANDROID_ABI}/${_reipan_vulkan_driver_name}")
    list(APPEND REIPAN_ANDROID_EXTRA_LIB_DEPENDS
            "${REIPAN_ANDROID_VULKAN_DRIVER}")
    message(STATUS "ReiPan: packaging vulkan driver ${_reipan_vulkan_driver_name}")
endif()

# The RmlUi UI loads the Crimson Text faces from resources/fonts at runtime
# (reipan_rmlui.cpp).  They are downloaded to the build tree by rmlui.cmake, not
# committed under resources/, so stage them into the APK assets alongside the
# resources directory that is copied wholesale.
set(REIPAN_ANDROID_FONT_COMMANDS)
set(REIPAN_ANDROID_FONT_DEPENDS)
if(REIPAN_RMLUI_FONT_FILES)
    list(APPEND REIPAN_ANDROID_FONT_COMMANDS
            COMMAND "${CMAKE_COMMAND}" -E make_directory "assets/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    ${REIPAN_RMLUI_FONT_FILES}
                    "assets/resources/fonts")
    list(APPEND REIPAN_ANDROID_FONT_DEPENDS ${REIPAN_RMLUI_FONT_FILES})
endif()

# Optional: bundle the game itself into the APK's assets/binary so the build is
# self-contained (the runtime prefers assets/binary over the media folder).  The
# files are STORED, not compressed, because the loader reads them by their byte
# range inside the APK (see reiPan_paths.cpp MountSlpsRootFromAssets).  Point
# REIPAN_ANDROID_GAME_DIR at a folder of IMG_BD.BIN + ZERO3.FHD + SLPS_255.44 (or
# a .iso), or drop them in android/assets_binary/.  Leave it empty to ship a
# game-less APK that reads from Android/media/<package>/binary instead.
set(REIPAN_ANDROID_GAME_DIR "" CACHE PATH
        "Folder of game files to bundle into the APK assets/binary (stored uncompressed).")
set(_reipan_game_src "${REIPAN_ANDROID_GAME_DIR}")
if(NOT _reipan_game_src AND EXISTS "${CMAKE_SOURCE_DIR}/android/assets_binary")
    set(_reipan_game_src "${CMAKE_SOURCE_DIR}/android/assets_binary")
endif()
set(REIPAN_ANDROID_GAME_COPY_COMMANDS)
set(REIPAN_ANDROID_GAME_ZIP_COMMANDS)
set(REIPAN_ANDROID_GAME_DEPENDS)
if(_reipan_game_src AND EXISTS "${_reipan_game_src}")
    list(APPEND REIPAN_ANDROID_GAME_COPY_COMMANDS
            COMMAND "${CMAKE_COMMAND}" -E make_directory "assets/binary"
            COMMAND "${CMAKE_COMMAND}" -E copy_directory
                    "${_reipan_game_src}"
                    "assets/binary")
    list(APPEND REIPAN_ANDROID_GAME_ZIP_COMMANDS
            COMMAND "${ZIP_BIN}" -0 -u -r -q
                    "${REIPAN_ANDROID_UNALIGNED_APK}"
                    "assets/binary")
    file(GLOB _reipan_game_files "${_reipan_game_src}/*")
    list(APPEND REIPAN_ANDROID_GAME_DEPENDS ${_reipan_game_files})
    message(STATUS "ReiPan: bundling game files from ${_reipan_game_src} into APK assets/binary (stored)")
else()
    message(STATUS "ReiPan: no bundled game files; APK will read from Android/media/<package>/binary")
endif()

add_custom_command(
        OUTPUT "${REIPAN_ANDROID_UNALIGNED_APK}"
        COMMAND "${CMAKE_COMMAND}" -E remove_directory "lib"
        COMMAND "${CMAKE_COMMAND}" -E remove_directory "assets"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "lib/${ANDROID_ABI}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "assets"
        COMMAND "${CMAKE_COMMAND}" -E copy
                "$<TARGET_PROPERTY:ReiPan-apk-linked,OUTPUT>"
                "${REIPAN_ANDROID_UNALIGNED_APK}"
        COMMAND "${CMAKE_COMMAND}" -E copy
                "$<TARGET_PROPERTY:ReiPan-dex,OUTPUT>"
                "classes.dex"
        COMMAND "${ZIP_BIN}" -u -q -j
                "${REIPAN_ANDROID_UNALIGNED_APK}"
                "classes.dex"
        COMMAND "${CMAKE_COMMAND}" -E copy
                "$<TARGET_FILE:SDL3::SDL3-shared>"
                "lib/${ANDROID_ABI}/$<TARGET_FILE_NAME:SDL3::SDL3-shared>"
        COMMAND "${ZIP_BIN}" -u -q
                "${REIPAN_ANDROID_UNALIGNED_APK}"
                "lib/${ANDROID_ABI}/$<TARGET_FILE_NAME:SDL3::SDL3-shared>"
        COMMAND "${CMAKE_COMMAND}" -E copy
                "$<TARGET_FILE:ReiPan>"
                "lib/${ANDROID_ABI}/$<TARGET_FILE_NAME:ReiPan>"
        COMMAND "${ZIP_BIN}" -u -q
                "${REIPAN_ANDROID_UNALIGNED_APK}"
                "lib/${ANDROID_ABI}/$<TARGET_FILE_NAME:ReiPan>"
        ${REIPAN_ANDROID_EXTRA_LIB_COMMANDS}
        COMMAND "${CMAKE_COMMAND}" -E copy_directory
                "${CMAKE_SOURCE_DIR}/resources"
                "assets/resources"
        ${REIPAN_ANDROID_FONT_COMMANDS}
        ${REIPAN_ANDROID_GAME_COPY_COMMANDS}
        COMMAND "${ZIP_BIN}" -u -r -q
                "${REIPAN_ANDROID_UNALIGNED_APK}"
                "assets"
                -x
                "assets/binary/*"
        ${REIPAN_ANDROID_GAME_ZIP_COMMANDS}
        DEPENDS
                ReiPan-apk-linked
                ReiPan-dex
                ReiPan
                SDL3::SDL3-shared
                ${REIPAN_ANDROID_EXTRA_LIB_DEPENDS}
                ${REIPAN_ANDROID_FONT_DEPENDS}
                ${REIPAN_ANDROID_GAME_DEPENDS}
                compile_shaders
        WORKING_DIRECTORY "${REIPAN_ANDROID_APK_WORK_DIR}"
        VERBATIM)
add_custom_target(ReiPan-unaligned-apk
        DEPENDS "${REIPAN_ANDROID_UNALIGNED_APK}")
set_property(TARGET ReiPan-unaligned-apk PROPERTY OUTPUT
        "${REIPAN_ANDROID_UNALIGNED_APK}")

sdl_apk_align(ReiPan-aligned-apk ReiPan-unaligned-apk
        OUTDIR "${REIPAN_ANDROID_INTERMEDIATES_DIR}")
sdl_apk_sign(ReiPan-apk ReiPan-aligned-apk
        KEYSTORE ReiPan-debug-keystore
        OUTPUT "${CMAKE_BINARY_DIR}/ReiPan.apk")

if(TARGET SdlAndroid::adb)
    add_custom_target(install-ReiPan
            COMMAND "${CMAKE_COMMAND}" -DACTION=install
                    "-DAPKS=$<TARGET_PROPERTY:ReiPan-apk,OUTPUT>"
                    -P "${sdl3_SOURCE_DIR}/cmake/android/SdlAndroidScript.cmake"
            DEPENDS ReiPan-apk
            VERBATIM)
    add_custom_target(start-ReiPan
            COMMAND "$<TARGET_FILE:SdlAndroid::adb>" shell am start-activity -S
                    "${REIPAN_ANDROID_PACKAGE}/org.reipan.GameActivity"
            VERBATIM)
    add_custom_target(uninstall-ReiPan
            COMMAND "$<TARGET_FILE:SdlAndroid::adb>" uninstall
                    "${REIPAN_ANDROID_PACKAGE}"
            VERBATIM)
endif()
