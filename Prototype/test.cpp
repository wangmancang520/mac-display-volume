// Exercise the same PCM and HAL property implementation linked into the plug-in.
#include <CoreAudio/CoreAudio.h>
#include <CoreFoundation/CoreFoundation.h>
// Only the physical-device name lookup is faked here.
static OSStatus readProperty(AudioObjectID id, const AudioObjectPropertyAddress* address,
                             UInt32 qualifierSize, const void* qualifier, UInt32* size, void* data) {
    if ((id == 1001 || id == 1002) && address->mSelector == kAudioObjectPropertyName) {
        *static_cast<CFStringRef*>(data) = id == 1001 ? CFSTR("GS27UK") : CFSTR("Second Display");
        *size = sizeof(CFStringRef);
        return noErr;
    }
    return AudioObjectGetPropertyData(id, address, qualifierSize, qualifier, size, data);
}
#define AudioObjectGetPropertyData readProperty
#include "../Driver/Sources/MacDisplayVolumeAudioDriver.cpp"
#undef AudioObjectGetPropertyData
#include <cassert>
#include <cstdio>

int main() {
    assert(chooseDisplay({10}, 0, 0) == 10);
    assert(chooseDisplay({20}, 10, 0) == 20);
    assert(chooseDisplay({}, 20, 0) == 0);
    assert(chooseDisplay({10, 20}, 0, 0) == 0);
    assert(chooseDisplay({10, 20}, 0, 20) == 20);
    assert(chooseDisplay({10, 20}, 10, 20) == 10);
    gDevicePublished.store(true);
    auto expectProperty = [](AudioObjectPropertySelector selector, CFStringRef expected) {
        auto address = MakeAddress(selector);
        UInt32 size = sizeof(CFStringRef);
        CFStringRef actual = nullptr;
        assert(GetPropertyData(gDriverRef, kObjectIDDevice, 0, &address, 0, nullptr,
                               size, &size, &actual) == noErr);
        assert(CFEqual(actual, expected));
        CFRelease(actual);
    };
    for (auto physical : {1001u, 1002u, 1001u}) {
        UpdateDisplayName(physical);
        expectProperty(kAudioObjectPropertyName, physical == 1001 ?
            CFSTR("GS27UK（可调音量）") : CFSTR("Second Display（可调音量）"));
        expectProperty(kAudioDevicePropertyDeviceUID, CFSTR("tech.soit.MacDisplayVolume.Device"));
    }
    auto readLevel = [](AudioObjectID channel, AudioObjectPropertySelector selector, Float32 value = 0.f) {
        auto address = MakeAddress(selector);
        UInt32 size = sizeof(value);
        assert(GetPropertyData(gDriverRef, channel, 0, &address, 0, nullptr, size, &size, &value) == noErr);
        return value;
    };
    auto setLevel = [](AudioObjectID channel, AudioObjectPropertySelector selector, Float32 value) {
        auto address = MakeAddress(selector);
        assert(SetPropertyData(gDriverRef, channel, 0, &address, 0, nullptr, sizeof(value), &value) == noErr);
    };
    const float silence = -std::numeric_limits<float>::infinity();
    auto near = [](float a, float b) { return a == b || std::abs(a - b) < 1e-5f; };
    auto rangeAddress = MakeAddress(kAudioLevelControlPropertyDecibelRange);
    AudioValueRange range {};
    UInt32 size = sizeof(range);
    assert(GetPropertyData(gDriverRef, kObjectIDVolumeLeft, 0, &rangeAddress, 0, nullptr,
                           size, &size, &range) == noErr);
    assert(range.mMinimum == silence && range.mMaximum == 0.0);

    struct Level { float gain, db; };
    for (const Level level : {Level{1.f, 0.f}, {0.5f, -6.0206f}, {0.25f, -12.0412f},
                              {0.12f, -18.416375f}, {0.0001f, -80.f}, {0.f, silence}}) {
        for (auto channel : {kObjectIDVolumeLeft, kObjectIDVolumeRight}) {
            setLevel(channel, kAudioLevelControlPropertyScalarValue, level.gain);
            assert(near(readLevel(channel, kAudioLevelControlPropertyDecibelValue), level.db));
            assert(near(readLevel(channel, kAudioLevelControlPropertyConvertScalarToDecibels, level.gain), level.db));
            assert(near(readLevel(channel, kAudioLevelControlPropertyConvertDecibelsToScalar, level.db), level.gain));
            setLevel(channel, kAudioLevelControlPropertyDecibelValue, level.db);
            assert(near(readLevel(channel, kAudioLevelControlPropertyScalarValue), level.gain));
        }
        std::array<Float32, 1024> samples;
        samples.fill(0.5f);
        StoreFrames(samples.data(), 512);
        assert(FetchFrames(samples.data(), 512) == 512);
        for (auto sample : samples) assert(near(sample, 0.5f * level.gain));
    }
    setLevel(kObjectIDVolumeLeft, kAudioLevelControlPropertyDecibelValue, 6.f);
    assert(readLevel(kObjectIDVolumeLeft, kAudioLevelControlPropertyScalarValue) == 1.f);
    assert(readLevel(kObjectIDVolumeRight, kAudioLevelControlPropertyScalarValue) == 0.f);
    puts("PASS: display routing, stable UID, HAL gain/dB round trips, stereo PCM and unity ceiling");
}
