// libFuzzer harness for AudioFile's public decoder: AudioFile<T>::loadFromMemory().
//
// The input is a raw WAV or AIFF file. loadFromMemory() sniffs the format
// (determineAudioFileFormat) and runs decodeWaveFile / decodeAiffFile (chunk walking in
// getIndexOfChunk, fourBytesToInt/twoBytesToInt, AIFF 80-bit sample rate, iXML chunk,
// per-bit-depth sample conversion). Every sample type the library is instantiated with
// has its own conversion code, so each input is decoded as float, double, int16_t and
// int32_t. A file that loads is re-encoded as WAV and AIFF (encodeWaveFile /
// encodeAiffFile) to exercise the writers on attacker-shaped buffers and metadata.
//
// No state survives an iteration: each AudioFile object is local, and error logging is
// switched off per object (shouldLogErrorsToConsole), not globally.
#include <cstddef>
#include <cstdint>
#include <vector>

#include "AudioFile.h"

template <typename T>
static void decodeAs (const std::vector<uint8_t>& bytes)
{
    AudioFile<T> audioFile;
    audioFile.shouldLogErrorsToConsole (false);

    std::vector<uint8_t> in (bytes); // older releases take a non-const reference
    if (! audioFile.loadFromMemory (in))
        return;

    // Touch the decoded metadata through the public getters.
    (void) audioFile.getSampleRate();
    (void) audioFile.getNumChannels();
    (void) audioFile.getNumSamplesPerChannel();
    (void) audioFile.getBitDepth();
    (void) audioFile.getLengthInSeconds();

    std::vector<uint8_t> out;
    audioFile.saveToMemory (out, AudioFileFormat::Wave);
    out.clear();
    audioFile.saveToMemory (out, AudioFileFormat::Aiff);
}

extern "C" int LLVMFuzzerTestOneInput (const uint8_t* data, size_t size)
{
    const std::vector<uint8_t> bytes (data, data + size);
    decodeAs<float> (bytes);
    decodeAs<double> (bytes);
    decodeAs<int16_t> (bytes);
    decodeAs<int32_t> (bytes);
    return 0;
}
