// Seed generator (run once by hand; its output is committed under mayhem/fuzz_load/testsuite/).
// Writes small WAV and AIFF files for every bit depth the library encodes, mono/stereo/multi-
// channel, WAV with and without an iXML chunk, using AudioFile's own encoder. No AIFF seed carries
// iXML: decodeAiffFile reads the AIFF iXML chunk size little-endian, so the encoder's own AIFF+iXML
// output triggers an out-of-bounds read (a real upstream bug; keep it out of the seed set).
#include <cmath>
#include <string>
#include "AudioFile.h"

template <typename T>
static void make (const std::string& dir, const std::string& name, AudioFileFormat fmt,
                  int channels, int bitDepth, int rate, int n, bool ixml)
{
    AudioFile<T> a;
    a.setAudioBufferSize (channels, n);
    for (int c = 0; c < channels; c++)
        for (int i = 0; i < n; i++)
        {
            double v = 0.8 * std::sin (2.0 * M_PI * (i + 3 * c) / 16.0);
            if constexpr (std::is_floating_point_v<T>)
                a.samples[c][i] = (T) v;
            else
                a.samples[c][i] = (T) (v * (std::is_same_v<T, int16_t> ? 32767.0 : 2147483647.0));
        }
    a.setBitDepth (bitDepth);
    a.setSampleRate (rate);
    if (ixml)
        a.iXMLChunk = "<BWFXML><IXML_VERSION>1.5</IXML_VERSION></BWFXML>";
    a.save (dir + "/" + name, fmt);
}

int main (int argc, char** argv)
{
    std::string d = argc > 1 ? argv[1] : ".";
    for (int bits : {8, 16, 24, 32})
    {
        std::string b = std::to_string (bits);
        make<float> (d, "wav_mono_" + b + ".wav", AudioFileFormat::Wave, 1, bits, 44100, 32, false);
        make<int32_t> (d, "wav_stereo_pcm_" + b + ".wav", AudioFileFormat::Wave, 2, bits, 48000, 24, bits == 16);
        make<float> (d, "aiff_stereo_" + b + ".aif", AudioFileFormat::Aiff, 2, bits, 44100, 24, false);
        make<int16_t> (d, "aiff_mono_" + b + ".aif", AudioFileFormat::Aiff, 1, bits, 22050, 32, false);
    }
    make<double> (d, "wav_6chan_24.wav", AudioFileFormat::Wave, 6, 24, 96000, 8, true);
    return 0;
}
