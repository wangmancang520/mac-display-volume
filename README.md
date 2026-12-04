<p align="center"><img src="Docs/Assets/display-follow-logo.png" width="112" alt="Mac Display Volume"></p>

# Mac Display Volume · DisplayFollow

[English](README.en.md)

用 macOS 控制中心的原生滑块调节外接显示器的音量。例如，选中 **GS27UK（可调音量）** 后，Mac 会先调节音频采样的幅度，再把声音送到 GS27UK。同一台显示器接游戏机或其他电脑时，仍可沿用自己的硬件音量设置。

这个分支基于 [Mac Display Volume](https://github.com/boyan01/mac-display-volume)，沿用它的单个虚拟输出。更换兼容显示器后，驱动可以切换播放目标，并用新显示器的名称更新代理。控制中心也会保留原始物理输出选项。

## 在 Mac 上试用

原型安装脚本用于升级**已经安装的 Mac Display Volume 驱动**。需要 Apple 芯片 Mac、macOS 15 或更新版本，以及包含 Swift 和 Clang 的 Apple 命令行开发工具。自动匹配的对象是当前以 48 kHz 运行、没有可写音量控件的双声道 HDMI 或 DisplayPort 输出。通过 USB-C 连接时，只要 Core Audio 将音频传输类型识别为 DisplayPort，也能参与匹配。

**直接安装**：从[发布页](https://github.com/wangmancang520/mac-display-volume/releases/latest)下载 v0.2.0 或更新版本的 pkg，双击即可安装应用和驱动。仅从源码测试时需要下方的构建步骤。

在本机检出的项目根目录运行以下命令。安装时需要管理员权限，会备份现有驱动并短暂重启 Core Audio。

```sh
Prototype/build.sh
Build/DisplayFollow/install.command
```

打开**控制中心 → 声音**，选中名称以 **（可调音量）** 结尾的输出，播放音频并拖动滑块。运行以下命令可以查看当前物理目标、代理 UID 和左右声道音量。

```sh
Build/DisplayFollow/inspect
```

## 更换显示器

保持代理选中，拔下第一台显示器，接上另一台兼容显示器，再运行一次 `inspect`。物理目标和代理名称应随之变化，代理 UID 应一直是 `tech.soit.MacDisplayVolume.Device`。拔掉所有符合条件的显示器后，驱动会从列表中撤下代理。

同时连接多台兼容显示器时，驱动优先保留上次使用且仍在线的目标，其次选择系统当前选中的物理显示器。遇到多个候选且无法自动确定时，可以在配套应用内指定目标。离开显示器时，驱动会按物理设备 UID 保存音量；换接口或扩展坞可能导致 UID 变化。

## 验证记录

| 检查项 | 结果 |
| --- | --- |
| GS27UK 的原生音量滑块 | 已在 macOS 27.2.1 上通过 DisplayPort 实测。拖动滑块时实际响度随之变化，播放期间 Core Audio 读到左右声道均为 18.75%。 |
| 软件音量衰减 | 第 1 格为 −37 dB，到第 7、11、16 格依次按每步 2、2.5、3 dB 递增，满格为 0 dB。滑块在相邻格之间按分贝连续插值，静音到第一格按振幅渐入。自动测试覆盖各档及档间中点的双声道 PCM 输出。 |
| 换屏与自动改名 | 自动测试覆盖六种目标选择场景，并模拟在两台显示器间往返，验证名称变化时代理 UID 一致。两台物理显示器之间的切换仍待实测。 |

## 恢复原驱动

```sh
Build/DisplayFollow/restore.command
```

脚本会从 `/Library/Audio/DisplayFollow-Original.driver` 恢复备份并重启 Core Audio。[Apache 2.0 许可证](LICENSE)。
