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

    const float expectedDB[] = {silence, -37, -35, -33, -31, -29, -27, -25,
                                -22.5f, -20, -17.5f, -15, -12, -9, -6, -3, 0};
    for (int halfStep = 0; halfStep <= 32; ++halfStep) {
        float position = halfStep / 32.f;
        float db = expectedDB[halfStep / 2];
        if (halfStep == 1) db = -43.0206f;
        else if (halfStep % 2) db = (db + expectedDB[halfStep / 2 + 1]) / 2;
        float expectedGain = std::pow(10.f, db / 20.f);
        for (auto channel : {kObjectIDVolumeLeft, kObjectIDVolumeRight}) {
            setLevel(channel, kAudioLevelControlPropertyScalarValue, position);
            assert(near(readLevel(channel, kAudioLevelControlPropertyDecibelValue), db));
            assert(near(readLevel(channel, kAudioLevelControlPropertyConvertScalarToDecibels, position), db));
            assert(near(readLevel(channel, kAudioLevelControlPropertyConvertDecibelsToScalar, db), position));
            setLevel(channel, kAudioLevelControlPropertyDecibelValue, db);
            assert(near(readLevel(channel, kAudioLevelControlPropertyScalarValue), position));
        }
        std::array<Float32, 1024> samples;
        samples.fill(0.5f);
        StoreFrames(samples.data(), 512);
        assert(FetchFrames(samples.data(), 512) == 512);
        for (auto sample : samples) assert(near(sample, 0.5f * expectedGain));
    }
    setLevel(kObjectIDVolumeLeft, kAudioLevelControlPropertyDecibelValue, 6.f);
    assert(readLevel(kObjectIDVolumeLeft, kAudioLevelControlPropertyScalarValue) == 1.f);
    assert(readLevel(kObjectIDVolumeRight, kAudioLevelControlPropertyScalarValue) == 1.f);
    puts("PASS: display routing, stable UID, HAL gain/dB round trips, stereo PCM and unity ceiling");
}
