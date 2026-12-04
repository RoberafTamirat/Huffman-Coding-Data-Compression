#ifndef HUFFMAN_DECODER_H
#define HUFFMAN_DECODER_H

/**
 * @file HuffmanDecoder.h
 * @brief Huffman Decoding module for lossless data decompression.
 * @author Member 5: Hermela Tadios (Role: Decoding and File Management Developer)
 * @group Group 7 - Design and Analysis of Algorithms (DAA)
 *
 * Responsibilities:
 *  1. Receive compressed binary data (packed bytes + validBitsInLastByte) from HuffmanEncoder.
 *  2. Traverse the reconstructed HuffmanTree ('0' -> left, '1' -> right).
 *  3. Recover the exact original characters without reading trailing padding bits.
 *  4. Safely handle edge cases: empty input and single-character trees.
 */

#include <cstdint>
#include <string>
#include <vector>

#include "core/HuffmanEncoder.h"

struct HuffmanNode;
class HuffmanTree;

/**
 * @class HuffmanDecoder
 * @brief Decodes Huffman-compressed bitstreams and packed byte payloads back into text.
 */
class HuffmanDecoder {
public:
    HuffmanDecoder() = default;

    /**
     * @brief Decode an EncodedPayload using a constructed HuffmanTree.
     * @param payload The encoded payload containing packedBytes and validBitsInLastByte.
     * @param tree The HuffmanTree used to encode the data.
     * @return The recovered original text.
     */
    [[nodiscard]] std::string decode(const EncodedPayload& payload,
                                     const HuffmanTree& tree) const;

    /**
     * @brief Decode packed bytes using a constructed HuffmanTree.
     * @param packedBytes MSB-first packed bytes.
     * @param validBitsInLastByte Number of valid bits in the final byte (1-8, or 0 if empty).
     * @param tree The HuffmanTree used to encode the data.
     * @return The recovered original text.
     */
    [[nodiscard]] std::string decode(const std::vector<uint8_t>& packedBytes,
                                     uint8_t validBitsInLastByte,
                                     const HuffmanTree& tree) const;

    /**
     * @brief Decode packed bytes using a Huffman tree root pointer.
     * @param packedBytes MSB-first packed bytes.
     * @param validBitsInLastByte Number of valid bits in the final byte (1-8, or 0 if empty).
     * @param root Pointer to the root node of the Huffman tree.
     * @return The recovered original text.
     */
    [[nodiscard]] std::string decode(const std::vector<uint8_t>& packedBytes,
                                     uint8_t validBitsInLastByte,
                                     const HuffmanNode* root) const;

    /**
     * @brief Decode a '0'/'1' bit string using a Huffman tree root pointer.
     * @param bitString Sequence of '0' and '1' characters.
     * @param root Pointer to the root node of the Huffman tree.
     * @return The recovered original text.
     */
    [[nodiscard]] std::string decodeBitString(const std::string& bitString,
                                              const HuffmanNode* root) const;
};

#endif // HUFFMAN_DECODER_H
