# FFmpeg -- the MPEG-2 video decoder behind sceMpegGetPicture().
#
# The PSS movies on the disc are MPEG-2 (sequence_extension on every sequence
# header, picture_coding_extension on every picture, full IPB GOPs), so an
# MPEG-1 decoder cannot be used.  Only three libraries are needed:
#
#   avcodec   the decoder itself
#   avutil    its frame/buffer types
#   swscale   YUV420P -> RGBA, which is the format the IPU produced
#
# avformat and swresample are deliberately absent: sceMpegDemuxPss() in
# sdk/libmpeg.cpp is a full PSS demultiplexer already, so avcodec is fed raw
# elementary-stream bytes, and the audio is plain PCM that needs no resampling.
#
# Windows uses the prebuilt tree under extern/ffmpeg. Other hosts build a
# static decoder from source, following MikuPan's build.

set(REIPAN_FFMPEG_ROOT "${CMAKE_SOURCE_DIR}/extern/ffmpeg"
        CACHE PATH "Root of the prebuilt FFmpeg tree (include/, lib/, bin/).")

set(REIPAN_FFMPEG_LIBS avcodec avutil swscale)
set(REIPAN_HAVE_FFMPEG OFF)

if(ANDROID)
    # Android links a prebuilt merged libffmpeg.so (built against c++_shared with
    # the MPEG-2 decoder enabled) shipped under extern/ffmpeg-android/<abi>/.
    set(REIPAN_ANDROID_FFMPEG_ROOT
            "${CMAKE_SOURCE_DIR}/extern/ffmpeg-android"
            CACHE PATH "Root containing Android FFmpeg prebuilt libraries, grouped by ABI.")
    set(REIPAN_ANDROID_FFMPEG_INCLUDE_DIR ""
            CACHE PATH "Optional Android FFmpeg include directory containing libavcodec/avcodec.h.")
    set(REIPAN_ANDROID_FFMPEG_LIBRARY ""
            CACHE FILEPATH "Optional path to a merged Android libffmpeg.so.")

    set(FFMPEG_ROOT "${REIPAN_ANDROID_FFMPEG_ROOT}/${ANDROID_ABI}")
    set(FFMPEG_INCLUDE_DIR)
    foreach(ffmpeg_include_dir
            "${REIPAN_ANDROID_FFMPEG_INCLUDE_DIR}"
            "${FFMPEG_ROOT}/include"
            "${REIPAN_ANDROID_FFMPEG_ROOT}/include")
        if(ffmpeg_include_dir
                AND EXISTS "${ffmpeg_include_dir}/libavcodec/avcodec.h")
            set(FFMPEG_INCLUDE_DIR "${ffmpeg_include_dir}")
            break()
        endif()
    endforeach()
    if(NOT FFMPEG_INCLUDE_DIR)
        message(FATAL_ERROR
                "Android FFmpeg headers (libavcodec/avcodec.h) were not found for "
                "${ANDROID_ABI} under ${REIPAN_ANDROID_FFMPEG_ROOT}.")
    endif()

    set(REIPAN_ANDROID_FFMPEG_SINGLE_LIBRARY)
    if(REIPAN_ANDROID_FFMPEG_LIBRARY)
        if(EXISTS "${REIPAN_ANDROID_FFMPEG_LIBRARY}")
            set(REIPAN_ANDROID_FFMPEG_SINGLE_LIBRARY
                    "${REIPAN_ANDROID_FFMPEG_LIBRARY}")
        else()
            message(FATAL_ERROR
                    "REIPAN_ANDROID_FFMPEG_LIBRARY does not exist: "
                    "${REIPAN_ANDROID_FFMPEG_LIBRARY}")
        endif()
    else()
        foreach(ffmpeg_lib_dir "${FFMPEG_ROOT}/lib" "${FFMPEG_ROOT}")
            if(EXISTS "${ffmpeg_lib_dir}/libffmpeg.so")
                set(REIPAN_ANDROID_FFMPEG_SINGLE_LIBRARY
                        "${ffmpeg_lib_dir}/libffmpeg.so")
                break()
            endif()
        endforeach()
    endif()

    if(REIPAN_ANDROID_FFMPEG_SINGLE_LIBRARY)
        message(STATUS
                "Using Android FFmpeg library: "
                "${REIPAN_ANDROID_FFMPEG_SINGLE_LIBRARY}")
        message(STATUS
                "Prebuilt Android FFmpeg must be linked with "
                "-Wl,-z,max-page-size=16384 for 16 KB page-size devices.")

        add_library(ffmpeg SHARED IMPORTED)
        set_target_properties(ffmpeg PROPERTIES
                IMPORTED_LOCATION "${REIPAN_ANDROID_FFMPEG_SINGLE_LIBRARY}"
                INTERFACE_INCLUDE_DIRECTORIES "${FFMPEG_INCLUDE_DIR}"
                INTERFACE_LINK_LIBRARIES "android;log")

        foreach(ffmpeg_lib IN LISTS REIPAN_FFMPEG_LIBS)
            add_library(${ffmpeg_lib} INTERFACE IMPORTED)
            set_target_properties(${ffmpeg_lib} PROPERTIES
                    INTERFACE_INCLUDE_DIRECTORIES "${FFMPEG_INCLUDE_DIR}"
                    INTERFACE_LINK_LIBRARIES ffmpeg)
        endforeach()

        set(REIPAN_ANDROID_SHARED_LIB_TARGETS ffmpeg)
    else()
        foreach(ffmpeg_lib IN LISTS REIPAN_FFMPEG_LIBS)
            set(ffmpeg_lib_path)
            foreach(ffmpeg_lib_dir "${FFMPEG_ROOT}/lib" "${FFMPEG_ROOT}")
                if(EXISTS "${ffmpeg_lib_dir}/lib${ffmpeg_lib}.so")
                    set(ffmpeg_lib_path
                            "${ffmpeg_lib_dir}/lib${ffmpeg_lib}.so")
                    break()
                endif()
            endforeach()
            if(NOT ffmpeg_lib_path)
                message(FATAL_ERROR
                        "Android FFmpeg library lib${ffmpeg_lib}.so was not found "
                        "for ${ANDROID_ABI} under ${REIPAN_ANDROID_FFMPEG_ROOT}.")
            endif()
            add_library(${ffmpeg_lib} SHARED IMPORTED)
            set_target_properties(${ffmpeg_lib} PROPERTIES
                    IMPORTED_LOCATION "${ffmpeg_lib_path}"
                    INTERFACE_INCLUDE_DIRECTORIES "${FFMPEG_INCLUDE_DIR}"
                    INTERFACE_LINK_LIBRARIES "android;log")
        endforeach()

        set(REIPAN_ANDROID_SHARED_LIB_TARGETS ${REIPAN_FFMPEG_LIBS})
    endif()

    set(REIPAN_HAVE_FFMPEG ON)
    message(STATUS
            "FFmpeg (Android ${ANDROID_ABI}) -- video decoding enabled.")
    return()
endif()

if(NOT WIN32)
    enable_language(C)
    include(FetchContent)
    include(ExternalProject)
    include(ProcessorCount)
    FetchContent_Declare(ffmpeg
            GIT_REPOSITORY https://github.com/FFmpeg/FFmpeg.git
            GIT_TAG n8.1
            GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(ffmpeg)

    find_program(BASH_EXECUTABLE bash REQUIRED)
    find_program(MAKE_EXECUTABLE make REQUIRED)
    find_package(Threads REQUIRED)
    ProcessorCount(FFMPEG_BUILD_JOBS)
    if(NOT FFMPEG_BUILD_JOBS)
        set(FFMPEG_BUILD_JOBS 1)
    endif()

    set(FFMPEG_PREFIX "${CMAKE_BINARY_DIR}/ffmpeg")
    set(FFMPEG_INCLUDE_DIR "${FFMPEG_PREFIX}/include")
    file(MAKE_DIRECTORY "${FFMPEG_INCLUDE_DIR}")
    ExternalProject_Add(ffmpeg_build
            SOURCE_DIR "${ffmpeg_SOURCE_DIR}"
            CONFIGURE_COMMAND ${BASH_EXECUTABLE} <SOURCE_DIR>/configure
                --prefix=${FFMPEG_PREFIX}
                --cc=${CMAKE_C_COMPILER}
                --disable-shared --enable-static --enable-pic
                --disable-programs --disable-doc --disable-debug
                --disable-autodetect --disable-x86asm --disable-everything
                --disable-avdevice --disable-avformat --disable-avfilter
                --disable-swresample
                --enable-avcodec --enable-avutil --enable-swscale
                --enable-decoder=mpeg2video --enable-parser=mpegvideo
            BUILD_COMMAND ${MAKE_EXECUTABLE} -j${FFMPEG_BUILD_JOBS}
            INSTALL_COMMAND ${MAKE_EXECUTABLE} install
            BUILD_BYPRODUCTS
                "${FFMPEG_PREFIX}/lib/libavcodec.a"
                "${FFMPEG_PREFIX}/lib/libavutil.a"
                "${FFMPEG_PREFIX}/lib/libswscale.a")

    foreach(ffmpeg_lib IN LISTS REIPAN_FFMPEG_LIBS)
        add_library(${ffmpeg_lib} STATIC IMPORTED)
        set_target_properties(${ffmpeg_lib} PROPERTIES
                IMPORTED_LOCATION "${FFMPEG_PREFIX}/lib/lib${ffmpeg_lib}.a"
                INTERFACE_INCLUDE_DIRECTORIES "${FFMPEG_INCLUDE_DIR}"
                INTERFACE_LINK_LIBRARIES "Threads::Threads;m;${CMAKE_DL_LIBS}")
        add_dependencies(${ffmpeg_lib} ffmpeg_build)
    endforeach()
    set_property(TARGET avcodec swscale APPEND PROPERTY INTERFACE_LINK_LIBRARIES avutil)
    set(REIPAN_HAVE_FFMPEG ON)
    message(STATUS "FFmpeg: building MPEG-2 decoder from source -- video decoding enabled.")
    return()
endif()

if(NOT EXISTS "${REIPAN_FFMPEG_ROOT}/include/libavcodec/avcodec.h")
    message(STATUS
            "FFmpeg not found at ${REIPAN_FFMPEG_ROOT} -- building without a "
            "video decoder.  Movies will play their audio over a black screen.")
    return()
endif()

set(FFMPEG_INCLUDE_DIR "${REIPAN_FFMPEG_ROOT}/include")

# Pick the import library flavour that matches the toolchain.  MinGW can
# usually link an MSVC .lib for a C DLL, but its own .dll.a is the path that
# always works, so prefer it when both are shipped.
function(_reipan_ffmpeg_implib out_var lib)
    set(candidates)
    if(WIN32)
        if(MSVC)
            list(APPEND candidates
                    "${REIPAN_FFMPEG_ROOT}/lib/${lib}.lib"
                    "${REIPAN_FFMPEG_ROOT}/lib/lib${lib}.dll.a")
        else()
            list(APPEND candidates
                    "${REIPAN_FFMPEG_ROOT}/lib/lib${lib}.dll.a"
                    "${REIPAN_FFMPEG_ROOT}/lib/${lib}.lib")
        endif()
    else()
        list(APPEND candidates
                "${REIPAN_FFMPEG_ROOT}/lib/lib${lib}.so"
                "${REIPAN_FFMPEG_ROOT}/lib/lib${lib}.a")
    endif()

    foreach(candidate IN LISTS candidates)
        if(EXISTS "${candidate}")
            set(${out_var} "${candidate}" PARENT_SCOPE)
            return()
        endif()
    endforeach()

    set(${out_var} "" PARENT_SCOPE)
endfunction()

foreach(ffmpeg_lib IN LISTS REIPAN_FFMPEG_LIBS)
    _reipan_ffmpeg_implib(ffmpeg_implib "${ffmpeg_lib}")
    if(NOT ffmpeg_implib)
        message(STATUS
                "FFmpeg tree at ${REIPAN_FFMPEG_ROOT} has headers but no import "
                "library for ${ffmpeg_lib} -- building without a video decoder.")
        return()
    endif()

    add_library(${ffmpeg_lib} SHARED IMPORTED)
    if(WIN32)
        set_target_properties(${ffmpeg_lib} PROPERTIES
                IMPORTED_IMPLIB "${ffmpeg_implib}"
                INTERFACE_INCLUDE_DIRECTORIES "${FFMPEG_INCLUDE_DIR}")
    else()
        set_target_properties(${ffmpeg_lib} PROPERTIES
                IMPORTED_LOCATION "${ffmpeg_implib}"
                INTERFACE_INCLUDE_DIRECTORIES "${FFMPEG_INCLUDE_DIR}")
    endif()
endforeach()

set(REIPAN_HAVE_FFMPEG ON)
message(STATUS "FFmpeg found at ${REIPAN_FFMPEG_ROOT} -- video decoding enabled.")
