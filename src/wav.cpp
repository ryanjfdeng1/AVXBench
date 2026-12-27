#include "avxbench/wav.hpp"

#include <cstdint>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace avxbench {
namespace {

std::uint16_t read_u16(std::istream& in) {
    unsigned char b[2]{};
    in.read(reinterpret_cast<char*>(b), 2);
    if (!in) throw std::runtime_error("Unexpected end of WAV file");
    return static_cast<std::uint16_t>(b[0] | (static_cast<std::uint16_t>(b[1]) << 8));
}

std::uint32_t read_u32(std::istream& in) {
    unsigned char b[4]{};
    in.read(reinterpret_cast<char*>(b), 4);
    if (!in) throw std::runtime_error("Unexpected end of WAV file");
    return static_cast<std::uint32_t>(b[0]) |
           (static_cast<std::uint32_t>(b[1]) << 8) |
           (static_cast<std::uint32_t>(b[2]) << 16) |
           (static_cast<std::uint32_t>(b[3]) << 24);
}

}  // namespace

double AudioBuffer::duration_seconds() const {
    return sample_rate > 0 ? static_cast<double>(samples.size()) / sample_rate : 0.0;
}

AudioBuffer load_pcm16_wav(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("Cannot open audio file: " + path);

    char riff[4]{};
    in.read(riff, 4);
    (void)read_u32(in);
    char wave[4]{};
    in.read(wave, 4);
    if (!in || std::string(riff, 4) != "RIFF" || std::string(wave, 4) != "WAVE") {
        throw std::runtime_error("Input is not a RIFF/WAVE file: " + path);
    }

    std::uint16_t format = 0, channels = 0, bits = 0;
    std::uint32_t sample_rate = 0;
    std::vector<unsigned char> bytes;
    bool have_fmt = false, have_data = false;

    while (in && (!have_fmt || !have_data)) {
        char id_buf[4]{};
        in.read(id_buf, 4);
        if (!in) break;
        const auto size = read_u32(in);
        const std::string id(id_buf, 4);

        if (id == "fmt ") {
            if (size < 16) throw std::runtime_error("Invalid WAV fmt chunk");
            format = read_u16(in);
            channels = read_u16(in);
            sample_rate = read_u32(in);
            (void)read_u32(in);
            (void)read_u16(in);
            bits = read_u16(in);
            if (size > 16) in.seekg(static_cast<std::streamoff>(size - 16), std::ios::cur);
            have_fmt = true;
        } else if (id == "data") {
            bytes.resize(size);
            in.read(reinterpret_cast<char*>(bytes.data()), static_cast<std::streamsize>(size));
            if (!in) throw std::runtime_error("Truncated WAV data chunk");
            have_data = true;
        } else {
            in.seekg(static_cast<std::streamoff>(size), std::ios::cur);
        }
        if ((size & 1U) != 0U) in.seekg(1, std::ios::cur);
    }

    if (!have_fmt || !have_data) throw std::runtime_error("WAV is missing fmt or data chunk");
    if (format != 1 || bits != 16) throw std::runtime_error("Only uncompressed PCM16 WAV is supported");
    if (channels != 1 || sample_rate != 16000) {
        throw std::runtime_error("Audio must be mono 16 kHz; convert it with ffmpeg (see docs/stage-1.md)");
    }
    if (bytes.empty() || (bytes.size() % 2U) != 0U) throw std::runtime_error("Invalid PCM16 data");

    AudioBuffer audio;
    audio.sample_rate = static_cast<int>(sample_rate);
    audio.channels = static_cast<int>(channels);
    audio.samples.reserve(bytes.size() / 2U);
    for (std::size_t i = 0; i < bytes.size(); i += 2) {
        const std::uint16_t raw = static_cast<std::uint16_t>(
            bytes[i] | (static_cast<std::uint16_t>(bytes[i + 1]) << 8));
        audio.samples.push_back(static_cast<float>(static_cast<std::int16_t>(raw)) / 32768.0f);
    }
    return audio;
}

}  // namespace avxbench
