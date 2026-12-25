# LSFG-Android-Application

Android 端应用工程（Kotlin + Jetpack Compose UI，JNI 桥接 Rust 原生实现），属于 [LSFG-Android-Plus](https://github.com/Brucelaw0327/LSFG-Android-Plus) 的子模块。

> 本分支为 **v0.2.0 纯 LSFG 4.0** 实现：原生渲染与帧生成逻辑已全部迁移至父仓库 [`rust/`](../rust) 的 Rust workspace（11 个 crate），旧版 C++ 渲染循环已移除。
> 完整的更新日志、功能说明与平台限制见父仓库 [README.md](../README.md)、[README_zh-CN.md](../README_zh-CN.md) 与 [CHANGELOG.md](../CHANGELOG.md)。

## 运行环境

- Android 14+（`minSdk 34`，`targetSdk 35`），仅 `arm64-v8a`，需 Vulkan 1.1
- 需 Steam 正版 [Lossless Scaling](https://store.steampowered.com/app/993360/Lossless_Scaling/) 并切换至 **`lsfg-vk` 测试分支**，从安装目录选择 `lsfg-vk.dll`；默认公开分支不含此文件
- 应用**不分发** `lsfg-vk.dll`，与 THS / Lossless Scaling / lsfg-vk 项目无关联

## 主要功能

- 三种捕获模式：MediaProjection、Shizuku、Root（特权模式按目标 UID 过滤图层）
- 自动识别当前屏幕刷新率并在 HUD 显示；仅保留「低延迟」与「自定义」节奏预设（EMA / 离群阈值 / 队列深度）
- 悬浮球与抽屉两种悬浮层入口，统一使用固定独立句柄窗口
- 主页与游戏内面板均为中英双语；无障碍前台探测过滤游戏助手等辅助浮层
- MediaProjection 模式下「刷新当前应用」需开启无障碍服务

## 构建

CMake 会调用 Cargo 编译父仓库 `rust/` 中的 crate（需安装 `aarch64-linux-android` Rust target），并链接为 `liblsfg-android.so`。

```bash
ANDROID_HOME=/path/to/android-sdk ANDROID_SDK_ROOT=/path/to/android-sdk \
  ./gradlew assembleRelease --no-daemon
```

正式签名属性（不入库）配置在用户级 `~/.gradle/gradle.properties`，变量名见 [`gradle.properties.example`](gradle.properties.example)。未配置时 release 构建会回退到 debug 签名。

## 许可

本工程使用 GPL-3.0，见 [LICENSE](LICENSE)。

---

# LSFG-Android-Application (English)

Android application module (Kotlin + Jetpack Compose UI, JNI bridge to Rust native code) of [LSFG-Android-Plus](https://github.com/Brucelaw0327/LSFG-Android-Plus).

This is the **v0.2.0 pure LSFG 4.0** branch: the native render/framegen implementation lives in the parent [`rust/`](../rust) workspace (11 crates); the legacy C++ render loop has been removed. See the parent [README.md](../README.md) and [CHANGELOG.md](../CHANGELOG.md) for full details.

- **Requirements**: Android 14+ (minSdk 34), arm64-v8a, Vulkan 1.1, and `lsfg-vk.dll` from the **`lsfg-vk` beta branch** of a legitimately owned Steam copy of Lossless Scaling (by THS). The DLL is not bundled; the app is not affiliated with THS, Lossless Scaling or the lsfg-vk project.
- **Features**: MediaProjection / Shizuku / Root capture, automatic live refresh-rate detection and HUD display, Low Latency + Custom pacing, floating-dot and drawer overlays, zh-CN/EN UI, accessibility foreground filtering.
- **Build**: CMake invokes Cargo on the parent `rust/` workspace (`aarch64-linux-android` target required). Configure release signing via user-level `~/.gradle/gradle.properties` as described in [`gradle.properties.example`](gradle.properties.example); otherwise release builds silently fall back to the debug key.
- **License**: GPL-3.0 — see [LICENSE](LICENSE).
