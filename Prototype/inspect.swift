import Foundation
import CoreAudio
let hw = AudioHardware()
do {
    let devices = try hw.outputDevices()
    let current = try hw.defaultOutputDevice()?.uid
    let target = try? hw.driverTargetOutputUID()
    print("默认输出:", devices.first { $0.uid == current }?.name ?? "无")
    print("物理目标:", devices.first { $0.uid == target }?.name ?? "未连接")
    guard let proxy = try hw.virtualDevice() else { print("代理已撤下"); exit(0) }
    print("代理:", proxy.name, " UID:", proxy.uid)
    for channel: UInt32 in [1, 2] {
        var addr = AudioObjectPropertyAddress(mSelector: kAudioDevicePropertyVolumeScalar, mScope: kAudioObjectPropertyScopeOutput, mElement: channel)
        var size = UInt32(MemoryLayout<Float>.size)
        var level: Float = 0
        var writable = DarwinBoolean(false)
        guard AudioObjectGetPropertyData(proxy.id, &addr, 0, nil, &size, &level) == 0,
              AudioObjectIsPropertySettable(proxy.id, &addr, &writable) == 0 else { throw NSError(domain:"读代理声道失败", code:1) }
        print("声道", channel, "音量", level, "可写", writable.boolValue)
    }
    guard let status = try? hw.driverStatus() else { print("当前驱动未提供诊断状态"); exit(0) }
    print("目标可用:",status.targetAvailable,"播放中:",status.isRunning,"物理输出回调帧数:", status.targetIOFrames, "错误:", status.targetStartError)
} catch { fputs("\(error.localizedDescription)\n", stderr); exit(1) }
