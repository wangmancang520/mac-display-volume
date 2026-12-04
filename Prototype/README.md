# DisplayFollow 本机原型

基于 boyan01/mac-display-volume 的 8e5156f2。沿用已有驱动的 UID、音频转发和系统音量控件。安装需要已有 MacDisplayVolumeAudio.driver；原版应用仍可使用。修改集中在 Driver/Sources 和 Prototype。上游的通用安装和卸载脚本不包含本原型的备份流程，请使用这里的命令。

## 测试

1. 从 Developer 项目目录的终端运行 Prototype/build.sh（本机编译可避免复制的构建产物被 macOS 拒载），再打开 Build/DisplayFollow/install.command。安装会短暂重启 Core Audio；旧驱动保存在 /Library/Audio/DisplayFollow-Original.driver。
2. 接上 GS27UK。控制中心应出现 GS27UK（可调音量）。如果 macOS 在重启音频服务时改选内建扬声器，手动选择一次这个代理。播放音频，把控制中心的滑块从 25% 往下拖，再向上拖。运行 Build/DisplayFollow/inspect 可查看默认输出、物理目标、代理 UID 和两个声道的实际数值。
3. 保持代理选中，拔掉 GS27UK，接入另一台双声道、48 kHz、通过 HDMI 或 DisplayPort 暴露且无可写声道音量的显示器。再次运行 inspect；名称和物理目标应改变，UID 应始终为 tech.soit.MacDisplayVolume.Device。返回 GS27UK 时检查之前离开该设备时保存的音量。驱动为新目标设置 25% 初始增益，macOS 可能恢复它记住的代理音量。以控制中心显示和 inspect 读数为准。
4. 拔屏时代理撤下。选中 USB 耳机后连接显示器，耳机应继续作为默认输出。多台候选时，优先保留上次在线目标；首次没有明确目标则可在原版应用里选择物理显示器。
5. 打开 Build/DisplayFollow/restore.command 可恢复安装前的驱动文件并重启音频服务。必要时重新选择原来的系统输出。

## 限制

原始硬件条目与代理都会出现在控制中心。扩展坞报告为 USB 音频、多声道和非 48 kHz 设备不参与自动匹配。每屏音量在离开设备时按 Core Audio UID 保存；换端口导致 UID 变化时视为新设备。模拟路由测试不代表物理换屏实测。
