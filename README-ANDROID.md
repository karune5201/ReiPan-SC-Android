# 零 刺青之声 —— Android 移植说明（ReiPan-SimplifiedChinese）

本仓库在原桌面版工程之上补充了 **Android（arm64-v8a）云编译**能力，图形/音频/输入全部沿用引擎既有的 SDL3 实现，视频解码复用预编译 FFmpeg，未改动原桌面行为（所有 Android 分支均由 `ANDROID` / `__ANDROID__` 隔离）。

## 一、改动清单

| 文件 | 作用 |
|---|---|
| `CMakeLists.txt` | `ANDROID` 时把引擎编成 `SHARED` 库、`OUTPUT_NAME "main"`；链接 `android log`；追加 16KB page-size 链接标志；跳过桌面专属的 resources/fonts POST_BUILD 拷贝；末尾 `include(reipan_android)` |
| `cmake/ffmpeg.cmake` | 新增 `ANDROID` 分支：从 `extern/ffmpeg-android/<abi>` 导入预编译 `libffmpeg.so`（avcodec/avutil/swscale 接口），注入 `log`/`android` 依赖与 `REIPAN_ANDROID_SHARED_LIB_TARGETS` |
| `cmake/reipan_android.cmake` | aapt2 / d8 / apksigner 手工打包流水线，产出 `build-android/ReiPan.apk`；打包 `libmain.so + libSDL3.so + libffmpeg.so + libc++_shared.so` 与 `assets/resources`（含 RmlUi 的 CrimsonText 字体与中文 LXGW 字体） |
| `android/AndroidManifest.xml.in` | 应用配置：包名 `pachisot.reipan`，唯一 `org.reipan.GameActivity`（横屏、`:game` 进程、`extractNativeLibs=true`） |
| `android/java/org/reipan/GameActivity.java`、`CrashLog.java` | SDLActivity 子类 + 崩溃日志捕获；`getMediaStoragePath()` 提供可写的 `Android/media/<包名>` 目录 |
| `src/reipan/io/reipan_android_storage.{h,cpp}` | 经 JNI 调 `getMediaStoragePath()` 解析可写数据根，回退 `SDL_GetAndroidExternalStoragePath`；并自动创建 `<media>/binary` 目录 |
| `src/reipan/io/reipan_paths.cpp` | `ComputeDataDir()` 增加 `__ANDROID__` 分支：数据根改为 `<media>/binary`，其余平台逻辑不变 |
| `src/reipan/io/reipan_android_touch.{h,cpp}` | 触屏虚拟手柄：把手指事件映射成引擎既有的键盘→手柄映射表的 scancode，并用 ImGui 前台上层绘制屏幕按键 |
| `src/reipan/io/reipan_input.cpp`、`reipan_ui.cpp`、`rendering/reipan_renderer.cpp` | 三处 `#ifdef __ANDROID__` 钩子：合并虚拟按键 / 绘制虚拟手柄 / 在事件循环里观察触摸 |
| `extern/ffmpeg-android/arm64-v8a/` | 预编译 `libffmpeg.so` + 头文件（供视频解码 `libmpeg_video.cpp` 使用） |
| `.github/workflows/Android.yml` | GitHub Actions 云编译：Ubuntu 24.04 + NDK 28 + SDK 35 + Ninja/ccache，产出并上传 APK |

## 二、图形/数据可行性要点

- 渲染层使用 **SDL_GPU（SPIR-V）**，Android 走 Vulkan 时直接读取已提交的 `resources/shaders/spirv/*.spv`，无需 GLES 改写；CI 关闭了 shadercross，仅校验 `.spv` 存在。
- `SDL_GetBasePath()` 在 Android 返回 `assets://`，因此 **只读资源**（着色器、字体、贴图）从 APK `assets/resources` 读取（`reipan_paths.cpp` 既有 `IsAssetUrl` 逻辑已支持）；**可写游戏数据/存档** 走 user dir（`SDL_GetPrefPath`）与 `<media>/binary`。

## 三、如何编译（GitHub 云端）

1. 把本仓库推到你的 GitHub（分支 `main`，或手动触发）。
2. 仓库 → **Actions** → 选 **Build Android APK** → **Run workflow**。
3. 成功后在该次运行页面下载工件 **零刺青之声-Android-arm64-v8a**，内含 `ReiPan.apk`。
4. 首次构建会拉取 SDL3 / RmlUi / FreeType / ImGui / spdlog 源码并编译，耗时较长；之后命中 ccache 与 FetchContent 缓存会快很多。

## 四、装到手机后放数据

APK 内置的只是**引擎与只读资源**；原版游戏数据需自行放入（与桌面版相同的一套数据）：

```
adb push <解压后的游戏数据> /storage/emulated/0/Android/media/pachisot.reipan/binary/
```

数据根需包含（中文版 SLPS_255.44 中文补丁所需）：
`IMG_BD.BIN`、`ZERO3.FHD`、`SLPS_255.44`（或兼容的 `.iso`），具体以桌面版 `binary/` 目录结构为准。启动后若找不到数据，logcat 里会有
`ReiPan paths: data = ...` 与缺失提示，同时启动时会在该 `binary/` 路径自动建目录。

## 五、已知边界

- `GameActivity` 里保留了 `openDataFolder()/exportLog()/nativeFolderSelected()`（与参考项目一致的可选功能），当前原生侧未接 SAF 目录选择，因此走的是“媒体目录 + adb push”的固定数据根方案；这些未被调用的方法不影响启动与运行。
- 触屏虚拟手柄覆盖常见操作（十字/双摇杆/四键/肩键/Start/Select），映射到引擎内置键盘回退表；未做按键布局自定义。
- minSdk 21，targetSdk 35；仅打 `arm64-v8a`。

## 六、Android 交互补充

- **返回键**：按安卓习惯逐级返回——先关 ImGui 调试菜单，再关 RmlUi 菜单（选项/暂停按 Esc 语义），游戏内则打开暂停界面，都没有才退出。
- **触控**：Android 上 ImGui 按钮/菜单行按屏幕密度放大（`ImGuiConfigFlags_IsTouchScreen` + FramePadding/ItemSpacing/GrabMinSize 等），显示器设置里有 `UI scale` 百分比可调（0 为随屏幕）。
- **Vulkan 驱动**：Settings > Graphics > Vulkan driver 可选自备驱动。把 `libvulkan_*.so` 放到 `<media>/driver/`（`/storage/emulated/0/Android/media/pachisot.reipan/driver/`）后重启；构建时也可 `-DREIPAN_ANDROID_VULKAN_DRIVER=/path/libvulkan_xxx.so` 打进 APK。选中后走 `SDL_HINT_VULKAN_LIBRARY`（SDL_Init 前设置），起不来会自动回退系统驱动。Graphics 菜单里另加了 Vertical sync 开关。
