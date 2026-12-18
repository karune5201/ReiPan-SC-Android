# 把游戏文件打进 APK（assets/binary）

从这个版本起，游戏数据可以有两个来源，运行期优先级如下：

1. **APK 内置**：`assets/binary/` 里如果有一整套可玩数据，优先用它启动（自包含，装完即玩，不再需要往手机拷文件）。
2. **外部目录**（回退）：APK 里没有可玩数据时，仍从
   `/storage/emulated/0/Android/media/pachisot.reipan/binary/`
   读取（旧的玩法不变：把解压文件或 `.iso` 丢进去即可）。

## 内置需要放什么

`assets/binary/` 下二选一：

- **解压文件**：`IMG_BD.BIN` + `ZERO3.FHD` + `SLPS_255.44`（三个都在同一层），或
- **一个镜像**：任意 `*.iso`（日版、含 SLPS_255.44 的完整盘；文件名建议用 ASCII，例如 `game.iso`）。

## 两种打进去的办法

### 办法一：跟着 CI 一起编译（推荐，无需本地安卓 SDK）

1. 在仓库里建目录 `android/assets_binary/`，把上面的文件直接放进去（不要再套一层 `binary/`）。
2. push 触发 GitHub Actions。CI 会把这些文件**以不压缩方式（stored）**写进 APK 的 `assets/binary/`。
   - 也可以给 CMake 传 `-DREIPAN_ANDROID_GAME_DIR=/你的/路径` 指向别处。
3. 产物就是自包含 APK，装上直接玩。

> 只有「stored（不压缩）」的 asset 才能被按字节区间读取，所以打包脚本用 `zip -0`。
> 不要手动用普通 `zip` 压进去（会变成 deflate，运行期读不到）。

### 办法二：给已有 APK 追加（本地有 build-tools 时）

见 `tools/inject_assets_binary.sh`：把游戏文件以 stored 方式追加到已有 APK，
再用仓库里的统一签名密钥重新签名。

## 说明

- 仓库默认**不**内置游戏文件（`android/assets_binary/` 不存在时就是空的），
  这样发行包体积小、也不分发受版权保护的数据；游戏数据由使用者自行放入。
- `ZERO3.FHD` 必须是**日版**（文件大小 276590 字节，内部文件数 7324）。
  欧版的是 285062 字节 / 7724 个文件，中文版引擎会拒绝（日志：
  `ZERO3.FHD=285062 ... file_num=7724 (want 7324)`）。
- 放入后启动日志应出现类似：
  - 解压：`ReiPan paths: bundled extracted game in APK => FindGameBeside=0`
  - 镜像：`ReiPan paths: bundled ISO game.iso in APK => FindGameInImage=0`
  - 数据根：`ReiPan paths: data   = apk:/binary/  (apk assets/binary)`
- 如果日志是 `asset binary/xxx is compressed; it must be stored uncompressed`，
  说明该文件被压缩了，改用办法一重打，或 `zip -0` 重压。
