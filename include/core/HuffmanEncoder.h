#ifndef HUFFMAN_ENCODER_H
#define HUFFMAN_ENCODER_H

/**
 * @file HuffmanEncoder.h
 * @brief Huffman Encoding and Bit-Packing module for lossless data compression.
 * @author Member 4: Mahlet Eyasu (Role: Huffman Encoding & Bit-Packing Engine)
 * @group Group 7 - Design and Analysis of Algorithms (DAA)
 *
 * Responsibilities:
 *  1. Recursively traverse the existing Huffman tree to generate prefix codes.
 *  2. Assign '0' to left branches and '1' to right branches.
 *  3. Build and maintain character-to-code mapping tables.
 *  4. Encode input text into a continuous binary bit sequence ("010101...").
 *  5. Pack individual bits into physical 8-bit bytes (uint8_t, MSB-first).
 *  6. Track the count of valid bits in the final byte and zero-pad the rest.
 *  7. Safely handle edge cases: empty input strings and single-character trees.
 *  8. Provide clean interfaces for integration with the GUI (Member 1)
 *     and the Decoder (Member 5).
 */

#include <string>
#include <vector>
#include <unordered_map>
#include <cstdint>
#include <cstddef>
#include <stdexcept>

// Include the existing HuffmanTree and HuffmanNode interfaces implemented by Member 3 (Feven Asefa).
// Uses relative and include-path resolution to ensure reliable compilation across all build setups.
#if __has_include("../../HuffmanTree.h")
    #include "../../HuffmanTree.h"
    #include "../../HuffmanNode.h"
#elif __has_include("HuffmanTree.h")
    #include "HuffmanTree.h"
    #include "HuffmanNode.h"
#elif __has_include("core/HuffmanTree.h")
    #include "core/HuffmanTree.h"
    #include "core/HuffmanNode.h"
#endif

// Forward declarations to guarantee pointer and reference validity
struct HuffmanNode;
class HuffmanTree;

/**
 * @struct EncodedPayload
 * @brief Encapsulates the complete result of the Huffman encoding and bit-packing process.
 *
 * This structure bridges the Encoder with downstream modules:
 *  - bitString: Used by Member 1 (GUI) for display and verification.
 *  - packedBytes: Used by Member 5 (FileHandler / Decoder) for binary file storage.
 *  - totalBits & validBitsInLastByte: Critical metadata for the Decoder to avoid
 *    reading trailing padding bits as false characters.
 */
struct EncodedPayload {
    /// Physical compressed bytes packed 8 bits per byte (MSB-first).
    std::vector<uint8_t> packedBytes;

    /// String representation of the binary stream (e.g. "11010011") for visualization & verification.
    std::string bitString;

    /// Total number of meaningful encoded bits in the stream.
    std::size_t totalBits{0};

    /// Number of valid bits in the final byte (1 to 8, or 0 if payload is empty).
    /// Bits beyond this in the last byte are zero-filled padding.
    uint8_t validBitsInLastByte{0};
};

/**
 * @class HuffmanEncoder
 * @brief Generates prefix codes from a Huffman tree, translates text to bitstreams,
 *        and packs bit sequences into physical bytes.
 */
class HuffmanEncoder {
public:
    /**
     * @brief Default constructor. Initializes an empty encoder state.
     */
    HuffmanEncoder() = default;

    /**
     * @brief Construct an encoder and immediately generate codes from an existing HuffmanTree.
     * @param tree The constructed HuffmanTree instance (from Member 3).
     */
    explicit HuffmanEncoder(const HuffmanTree& tree);

    /**
     * @brief Construct an encoder and immediately generate codes from a tree root node.
     * @param root Pointer to the root node of the Huffman tree.
     */
    explicit HuffmanEncoder(const HuffmanNode* root);

    /**
     * @brief Clear all existing code mappings and reset the encoder state.
     */
    void clear() noexcept;

    /**
     * @brief Traverse the provided HuffmanTree and generate the character-to-code table.
     *
     * Traversal rules:
     *  - Branching Left:  appends '0'
     *  - Branching Right: appends '1'
     *  - Single-character tree (root is a leaf): assigns the canonical code "0"
     *  - Empty tree (root is nullptr): results in an empty code table
     *
     * @param tree The HuffmanTree containing the constructed tree.
     */
    void buildCodeTable(const HuffmanTree& tree);

    /**
     * @brief Traverse the Huffman tree from the given root node and generate prefix codes.
     * @param root Pointer to the root node of the tree.
     */
    void buildCodeTable(const HuffmanNode* root);

    /**
     * @brief Translate input text into an uncompressed binary bit string of '0's and '1's.
     *
     * Edge case handling:
     *  - If text is empty (""), returns an empty string ("").
     *  - If text contains a character not in the code table, throws std::invalid_argument.
     *
     * @param text The input source text to encode.
     * @return String of '0' and '1' characters representing the encoded bit sequence.
     * @throws std::invalid_argument if a character in the text is missing from the code table.
     */
    [[nodiscard]] std::string encodeToBitString(const std::string& text) const;

    /**
     * @brief Pack a binary string of '0's and '1's into physical 8-bit bytes (uint8_t).
     *
     * Packing details:
     *  - Packed MSB-first: the first bit character is placed at bit 7 (0x80) of the first byte,
     *    the second at bit 6 (0x40), etc.
     *  - Tracks validBitsInLastByte: if totalBits % 8 != 0, trailing bits in the last byte
     *    are padded with 0s and the exact valid count is recorded in the payload.
     *  - If bitString is empty, returns an empty payload with totalBits = 0 and validBitsInLastByte = 0.
     *
     * @param bitString Sequence of '0' and '1' characters.
     * @return EncodedPayload containing packed bytes and padding metadata.
     * @throws std::invalid_argument if bitString contains characters other than '0' and '1'.
     */
    [[nodiscard]] EncodedPayload packBits(const std::string& bitString) const;

    /**
     * @brief Full end-to-end encoding pipeline: text -> bit sequence -> packed bytes.
     * Uses the internally stored code table.
     *
     * @param text The input text to encode.
     * @return Complete EncodedPayload structure with packed bytes, bit string, and metadata.
     */
    [[nodiscard]] EncodedPayload encode(const std::string& text) const;

    /**
     * @brief Convenience helper: build code table from tree, then encode text in one call.
     *
     * @param text The input text to encode.
     * @param tree The HuffmanTree to use for encoding.
     * @return Complete EncodedPayload structure.
     */
    [[nodiscard]] EncodedPayload encode(const std::string& text, const HuffmanTree& tree);

    /**
     * @brief Get the generated character-to-Huffman-code mapping table.
     * @return Const reference to the unordered map (char -> string code).
     */
    [[nodiscard]] const std::unordered_map<char, std::string>& getCodeTable() const noexcept;

    /**
     * @brief Look up the Huffman binary code for a specific character.
     * @param ch The target character.
     * @return The prefix binary code string (e.g. "010").
     * @throws std::out_of_range if the character is not present in the code table.
     */
    [[nodiscard]] std::string getCode(char ch) const;

    /**
     * @brief Check whether a specific character exists in the current code table.
     * @param ch The character to query.
     * @return true if character has an assigned code, false otherwise.
     */
    [[nodiscard]] bool hasCode(char ch) const noexcept;

    /**
     * @brief Check whether the encoder currently has any codes generated.
     * @return true if the code table is empty, false otherwise.
     */
    [[nodiscard]] bool isEmpty() const noexcept;

    /**
     * @brief Get the number of unique characters mapped in the code table.
     * @return Number of entries in the code table.
     */
    [[nodiscard]] std::size_t getUniqueCharacterCount() const noexcept;

    // =========================================================================
    // Decoder Verification & Testing Utilities
    // =========================================================================

    /**
     * @brief Utility function to unpack bytes back into a bit string ('0' and '1').
     *
     * Provided for testing, roundtrip verification, and sharing with Member 5 (Decoder).
     * Reconstructs the exact bit sequence from packed bytes using the validBits metadata.
     *
     * @param packedBytes Vector of physical packed bytes.
     * @param totalBits Expected total number of valid bits.
     * @param validBitsInLastByte Number of valid bits in the final byte (1-8, or 0 if empty).
     * @return The unpacked binary string of '0's and '1's.
     */
    [[nodiscard]] static std::string unpackBits(
        const std::vector<uint8_t>& packedBytes,
        std::size_t totalBits,
        uint8_t validBitsInLastByte
    );

private:
    /**
     * @brief Recursive helper method to perform Depth-First Search (DFS) on the Huffman tree.
     *
     * Traversal logic:
     *  - If current node is a leaf: codeTable_[node->character] = currentCode
     *  - If current node has left child:  recurse with (node->left,  currentCode + "0")
     *  - If current node has right child: recurse with (node->right, currentCode + "1")
     *
     * @param node Current node in the tree traversal.
     * @param currentCode Binary code accumulated along the path from root.
     */
    void generateCodesRecursive(const HuffmanNode* node, const std::string& currentCode);

    /// Character-to-Huffman-code lookup table (e.g., 'A' -> "010", 'B' -> "11")
    std::unordered_map<char, std::string> codeTable_;
};

#endif // HUFFMAN_ENCODER_H
