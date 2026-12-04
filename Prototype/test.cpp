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
    auto gain = MakeAddress(kAudioLevelControlPropertyScalarValue);
    for (Float32 scalar : {0.25f, 0.12f, 0.f}) {
        for (auto channel : {kObjectIDVolumeLeft, kObjectIDVolumeRight}) {
            assert(SetPropertyData(gDriverRef, channel, 0, &gain, 0, nullptr, sizeof(scalar), &scalar) == noErr);
        }
        std::array<Float32, 1024> samples;
        samples.fill(0.5f);
        StoreFrames(samples.data(), 512);
        assert(FetchFrames(samples.data(), 512) == 512);
        for (auto sample : samples) assert(sample == 0.5f * scalar);
    }
    puts("PASS: six target selection cases, three name/UID checks and actual stereo PCM attenuation at 25%, 12%, 0%");
}
