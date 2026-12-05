#ifndef FILE_HANDLER_H
#define FILE_HANDLER_H

/**
 * @file FileHandler.h
 * @brief File I/O and compressed archive management for Huffman Coding.
 * @author Member 5: Hermela Tadios (Role: Decoding and File Management Developer)
 * @group Group 7 - Design and Analysis of Algorithms (DAA)
 *
 * Responsibilities:
 *  1. Read original text from .txt files.
 *  2. Save compressed data and frequency metadata into a self-contained binary file.
 *  3. Preserve validBitsInLastByte so trailing padding bits are never misread.
 *  4. Load previously saved compressed files and reconstruct the HuffmanTree.
 *  5. Decompress loaded files and write recovered text into a new .txt file.
 */

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "core/HuffmanEncoder.h"

/**
 * @struct CompressedFileData
 * @brief In-memory representation of a loaded compressed Huffman file.
 */
struct CompressedFileData {
    std::vector<std::pair<char, int>> frequencies;
    std::vector<uint8_t> packedBytes;
    uint8_t validBitsInLastByte{0};
};

/**
 * @class FileHandler
 * @brief Handles reading/writing plain text files and saving/loading compressed Huffman files.
 */
class FileHandler {
public:
    static constexpr uint8_t FORMAT_VERSION = 1;

    FileHandler() = default;

    /**
     * @brief Read the entire contents of a text file.
     * @param filePath Path to the input .txt file.
     * @return File contents as a std::string (empty string if file is empty).
     * @throws std::runtime_error if the file cannot be opened or read.
     */
    [[nodiscard]] std::string readTextFile(const std::string& filePath) const;

    /**
     * @brief Write text content to a file.
     * @param filePath Path to the output .txt file.
     * @param text Text content to write.
     * @throws std::runtime_error if the file cannot be opened or written.
     */
    void writeTextFile(const std::string& filePath, const std::string& text) const;

    /**
     * @brief Save compressed payload and frequency table to a binary file.
     * @param filePath Path to the output compressed file.
     * @param frequencies Character frequency pairs needed to reconstruct the HuffmanTree.
     * @param payload EncodedPayload produced by HuffmanEncoder.
     */
    void saveCompressedFile(const std::string& filePath,
                            const std::vector<std::pair<char, int>>& frequencies,
                            const EncodedPayload& payload) const;

    /**
     * @brief Save compressed bytes, valid-bit count, and frequency table to a binary file.
     * @param filePath Path to the output compressed file.
     * @param frequencies Character frequency pairs needed to reconstruct the HuffmanTree.
     * @param packedBytes MSB-first packed bytes.
     * @param validBitsInLastByte Number of valid bits in the final byte (1-8, or 0 if empty).
     */
    void saveCompressedFile(const std::string& filePath,
                            const std::vector<std::pair<char, int>>& frequencies,
                            const std::vector<uint8_t>& packedBytes,
                            uint8_t validBitsInLastByte) const;

    /**
     * @brief Load a previously saved compressed binary file.
     * @param filePath Path to the compressed file.
     * @return CompressedFileData containing frequencies, packedBytes, and validBitsInLastByte.
     * @throws std::runtime_error if the file cannot be opened, is corrupted, or has an invalid header.
     */
    [[nodiscard]] CompressedFileData loadCompressedFile(const std::string& filePath) const;

    /**
     * @brief Load a compressed file, reconstruct the HuffmanTree, decode, and write to a .txt file.
     * @param compressedFilePath Path to the input compressed file.
     * @param outputTextFilePath Path to the output recovered .txt file.
     * @return The recovered text.
     */
    std::string decompressFile(const std::string& compressedFilePath,
                               const std::string& outputTextFilePath) const;
};

#endif // FILE_HANDLER_H
