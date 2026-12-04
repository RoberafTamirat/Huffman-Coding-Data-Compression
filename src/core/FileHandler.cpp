#include "core/FileHandler.h"

#include <array>
#include <cstddef>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "HuffmanTree.h"
#include "core/HuffmanDecoder.h"

namespace {
constexpr std::array<char, 4> MAGIC_HEADER = {'H', 'U', 'F', 'F'};

template <typename T>
void writeBinary(std::ofstream& out, const T& value) {
    out.write(reinterpret_cast<const char*>(&value), sizeof(T));
}

template <typename T>
void readBinary(std::ifstream& in, T& value) {
    in.read(reinterpret_cast<char*>(&value), sizeof(T));
}
} // namespace

std::string FileHandler::readTextFile(const std::string& filePath) const {
    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open()) {
        throw std::runtime_error("FileHandler::readTextFile: failed to open file: " + filePath);
    }

    return std::string(std::istreambuf_iterator<char>(in),
                       std::istreambuf_iterator<char>());
}

void FileHandler::writeTextFile(const std::string& filePath, const std::string& text) const {
    std::ofstream out(filePath, std::ios::binary);
    if (!out.is_open()) {
        throw std::runtime_error("FileHandler::writeTextFile: failed to open file for writing: " + filePath);
    }

    if (!text.empty()) {
        out.write(text.data(), static_cast<std::streamsize>(text.size()));
    }

    if (!out.good()) {
        throw std::runtime_error("FileHandler::writeTextFile: error writing to file: " + filePath);
    }
}

void FileHandler::saveCompressedFile(const std::string& filePath,
                                     const std::vector<std::pair<char, int>>& frequencies,
                                     const EncodedPayload& payload) const {
    saveCompressedFile(filePath, frequencies, payload.packedBytes, payload.validBitsInLastByte);
}

void FileHandler::saveCompressedFile(const std::string& filePath,
                                     const std::vector<std::pair<char, int>>& frequencies,
                                     const std::vector<uint8_t>& packedBytes,
                                     uint8_t validBitsInLastByte) const {
    if (packedBytes.empty() && validBitsInLastByte != 0) {
        throw std::invalid_argument("FileHandler::saveCompressedFile: validBitsInLastByte must be 0 when packedBytes is empty.");
    }
    if (!packedBytes.empty() && (validBitsInLastByte == 0 || validBitsInLastByte > 8)) {
        throw std::invalid_argument("FileHandler::saveCompressedFile: validBitsInLastByte must be between 1 and 8.");
    }

    std::ofstream out(filePath, std::ios::binary);
    if (!out.is_open()) {
        throw std::runtime_error("FileHandler::saveCompressedFile: failed to open file for writing: " + filePath);
    }

    out.write(MAGIC_HEADER.data(), static_cast<std::streamsize>(MAGIC_HEADER.size()));
    const uint8_t version = FORMAT_VERSION;
    writeBinary(out, version);

    const uint16_t freqCount = static_cast<uint16_t>(frequencies.size());
    writeBinary(out, freqCount);

    for (const auto& entry : frequencies) {
        const char ch = entry.first;
        const int32_t freq = static_cast<int32_t>(entry.second);
        writeBinary(out, ch);
        writeBinary(out, freq);
    }

    writeBinary(out, validBitsInLastByte);

    const uint64_t payloadSize = static_cast<uint64_t>(packedBytes.size());
    writeBinary(out, payloadSize);

    if (!packedBytes.empty()) {
        out.write(reinterpret_cast<const char*>(packedBytes.data()),
                  static_cast<std::streamsize>(packedBytes.size()));
    }

    if (!out.good()) {
        throw std::runtime_error("FileHandler::saveCompressedFile: error writing compressed file: " + filePath);
    }
}

CompressedFileData FileHandler::loadCompressedFile(const std::string& filePath) const {
    std::ifstream in(filePath, std::ios::binary);
    if (!in.is_open()) {
        throw std::runtime_error("FileHandler::loadCompressedFile: failed to open file: " + filePath);
    }

    std::array<char, 4> magic{};
    in.read(magic.data(), static_cast<std::streamsize>(magic.size()));
    if (!in.good() || magic != MAGIC_HEADER) {
        throw std::runtime_error("FileHandler::loadCompressedFile: invalid magic header in file: " + filePath);
    }

    uint8_t version = 0;
    readBinary(in, version);
    if (!in.good() || version != FORMAT_VERSION) {
        throw std::runtime_error("FileHandler::loadCompressedFile: unsupported format version in file: " + filePath);
    }

    uint16_t freqCount = 0;
    readBinary(in, freqCount);
    if (!in.good()) {
        throw std::runtime_error("FileHandler::loadCompressedFile: failed to read frequency table size.");
    }

    CompressedFileData data;
    data.frequencies.reserve(freqCount);
    for (uint16_t i = 0; i < freqCount; ++i) {
        char ch = 0;
        int32_t freq = 0;
        readBinary(in, ch);
        readBinary(in, freq);
        if (!in.good() || freq <= 0) {
            throw std::runtime_error("FileHandler::loadCompressedFile: corrupted frequency entry.");
        }
        data.frequencies.emplace_back(ch, static_cast<int>(freq));
    }

    readBinary(in, data.validBitsInLastByte);
    uint64_t payloadSize = 0;
    readBinary(in, payloadSize);
    if (!in.good()) {
        throw std::runtime_error("FileHandler::loadCompressedFile: failed to read payload metadata.");
    }

    if (payloadSize > 0) {
        data.packedBytes.resize(static_cast<std::size_t>(payloadSize));
        in.read(reinterpret_cast<char*>(data.packedBytes.data()),
                static_cast<std::streamsize>(payloadSize));
        if (!in.good()) {
            throw std::runtime_error("FileHandler::loadCompressedFile: truncated payload data.");
        }
    }

    return data;
}

std::string FileHandler::decompressFile(const std::string& compressedFilePath,
                                        const std::string& outputTextFilePath) const {
    const CompressedFileData data = loadCompressedFile(compressedFilePath);

    HuffmanTree tree;
    if (!data.frequencies.empty()) {
        tree.buildTree(data.frequencies);
    }

    HuffmanDecoder decoder;
    const std::string recoveredText =
        decoder.decode(data.packedBytes, data.validBitsInLastByte, tree);

    writeTextFile(outputTextFilePath, recoveredText);
    return recoveredText;
}
