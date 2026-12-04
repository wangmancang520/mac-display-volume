// Exercise the same PCM and HAL property implementation linked into the plug-in.
#include "../Driver/Sources/MacDisplayVolumeAudioDriver.cpp"
#include <cassert>
#include <cstdio>

int main() {
    assert(chooseDisplay({10}, 0, 0) == 10);
    assert(chooseDisplay({20}, 10, 0) == 20);
    assert(chooseDisplay({}, 20, 0) == 0);
    assert(chooseDisplay({10, 20}, 0, 0) == 0);
    assert(chooseDisplay({10, 20}, 0, 20) == 20);
    assert(chooseDisplay({10, 20}, 10, 20) == 10);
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
    puts("PASS: six target selection cases and actual stereo PCM attenuation at 25%, 12%, 0%");
}
