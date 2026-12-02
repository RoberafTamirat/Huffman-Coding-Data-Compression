/**
 * @file HuffmanEncoder.cpp
 * @brief Implementation of Huffman encoding, code generation, and bit-packing.
 * @author Member 4: Mahlet Eyasu (Role: Huffman Encoding & Bit-Packing Engine)
 * @group Group 7 - Design and Analysis of Algorithms (DAA)
 */

#if __has_include("core/HuffmanEncoder.h")
    #include "core/HuffmanEncoder.h"
#elif __has_include("HuffmanEncoder.h")
    #include "HuffmanEncoder.h"
#else
    #include "../../include/core/HuffmanEncoder.h"
#endif

#include <stdexcept>
#include <string>

HuffmanEncoder::HuffmanEncoder(const HuffmanTree& tree) {
    buildCodeTable(tree);
}

HuffmanEncoder::HuffmanEncoder(const HuffmanNode* root) {
    buildCodeTable(root);
}

void HuffmanEncoder::clear() noexcept {
    codeTable_.clear();
}

void HuffmanEncoder::buildCodeTable(const HuffmanTree& tree) {
    buildCodeTable(tree.getRoot());
}

void HuffmanEncoder::buildCodeTable(const HuffmanNode* root) {
    clear();

    if (root == nullptr) {
        return;
    }

    // Special Case: Single-character tree
    // When the input text contains only one unique character (e.g. "AAAA" or "A"),
    // the root node is already a leaf node with no child branches.
    // In accordance with standard Huffman conventions, assign the canonical code "0".
    if (root->isLeaf()) {
        codeTable_[root->character] = "0";
        return;
    }

    // Normal Case: Recursively traverse binary tree starting with empty code path
    generateCodesRecursive(root, "");
}

void HuffmanEncoder::generateCodesRecursive(const HuffmanNode* node, const std::string& currentCode) {
    if (node == nullptr) {
        return;
    }

    // Leaf node reached: record the accumulated binary prefix code for this character
    if (node->isLeaf()) {
        codeTable_[node->character] = currentCode;
        return;
    }

    // Rule 1: Traverse Left branch -> append '0'
    if (node->left != nullptr) {
        generateCodesRecursive(node->left, currentCode + "0");
    }

    // Rule 2: Traverse Right branch -> append '1'
    if (node->right != nullptr) {
        generateCodesRecursive(node->right, currentCode + "1");
    }
}

std::string HuffmanEncoder::encodeToBitString(const std::string& text) const {
    if (text.empty()) {
        return "";
    }

    if (codeTable_.empty()) {
        throw std::invalid_argument(
            "Cannot encode text: Huffman code table is empty. Please build the code table from a tree first."
        );
    }

    std::string bitString;
    // Pre-reserve memory to minimize heap reallocations (heuristic: ~4 bits per character)
    bitString.reserve(text.size() * 4);

    for (char c : text) {
        auto it = codeTable_.find(c);
        if (it == codeTable_.end()) {
            std::string errMsg = "Encoding error: Character '";
            errMsg += c;
            errMsg += "' (ASCII code " +
                      std::to_string(static_cast<int>(static_cast<unsigned char>(c))) +
                      ") is not present in the Huffman code table.";
            throw std::invalid_argument(errMsg);
        }
        bitString += it->second;
    }

    return bitString;
}

EncodedPayload HuffmanEncoder::packBits(const std::string& bitString) const {
    EncodedPayload payload;
    payload.bitString = bitString;
    payload.totalBits = bitString.size();

    // Handle empty input edge case
    if (bitString.empty()) {
        payload.validBitsInLastByte = 0;
        return payload;
    }

    // Validate that bitString consists strictly of '0' and '1' characters
    for (char b : bitString) {
        if (b != '0' && b != '1') {
            throw std::invalid_argument(
                std::string("Invalid bit character '") + b +
                "' in bitstream. Only '0' and '1' are permitted."
            );
        }
    }

    // Calculate number of physical bytes needed: ceil(totalBits / 8)
    const std::size_t numBytes = (payload.totalBits + 7) / 8;
    payload.packedBytes.reserve(numBytes);

    uint8_t currentByte = 0;
    uint8_t bitIndexInByte = 0; // 0 to 7: tracks bit position within current byte (0 = MSB)

    for (char b : bitString) {
        if (b == '1') {
            // MSB-first packing: bit 0 of the stream is placed at bit 7 (0x80) of the byte
            currentByte |= static_cast<uint8_t>(1 << (7 - bitIndexInByte));
        }
        ++bitIndexInByte;

        // When 8 bits have accumulated, commit the completed byte
        if (bitIndexInByte == 8) {
            payload.packedBytes.push_back(currentByte);
            currentByte = 0;
            bitIndexInByte = 0;
        }
    }

    // If remaining bits exist in the final partial byte, pad with zeros and commit
    if (bitIndexInByte > 0) {
        // Trailing bits remain 0 by initialization
        payload.packedBytes.push_back(currentByte);
        payload.validBitsInLastByte = bitIndexInByte;
    } else {
        // Stream length was an exact multiple of 8
        payload.validBitsInLastByte = 8;
    }

    return payload;
}

EncodedPayload HuffmanEncoder::encode(const std::string& text) const {
    if (text.empty()) {
        EncodedPayload payload;
        payload.bitString = "";
        payload.totalBits = 0;
        payload.validBitsInLastByte = 0;
        return payload;
    }

    std::string bits = encodeToBitString(text);
    return packBits(bits);
}

EncodedPayload HuffmanEncoder::encode(const std::string& text, const HuffmanTree& tree) {
    buildCodeTable(tree);
    return encode(text);
}

const std::unordered_map<char, std::string>& HuffmanEncoder::getCodeTable() const noexcept {
    return codeTable_;
}

std::string HuffmanEncoder::getCode(char ch) const {
    auto it = codeTable_.find(ch);
    if (it == codeTable_.end()) {
        std::string errMsg = "Character '";
        errMsg += ch;
        errMsg += "' is not present in the Huffman code table.";
        throw std::out_of_range(errMsg);
    }
    return it->second;
}

bool HuffmanEncoder::hasCode(char ch) const noexcept {
    return codeTable_.find(ch) != codeTable_.end();
}

bool HuffmanEncoder::isEmpty() const noexcept {
    return codeTable_.empty();
}

std::size_t HuffmanEncoder::getUniqueCharacterCount() const noexcept {
    return codeTable_.size();
}

std::string HuffmanEncoder::unpackBits(
    const std::vector<uint8_t>& packedBytes,
    std::size_t totalBits,
    uint8_t validBitsInLastByte
) {
    if (totalBits == 0 || packedBytes.empty()) {
        return "";
    }

    const std::size_t expectedBytes = (totalBits + 7) / 8;
    if (packedBytes.size() != expectedBytes) {
        throw std::invalid_argument(
            "Packed byte vector size (" + std::to_string(packedBytes.size()) +
            ") does not match expected byte count (" + std::to_string(expectedBytes) +
            ") for totalBits=" + std::to_string(totalBits)
        );
    }

    const uint8_t expectedLastValid = static_cast<uint8_t>(totalBits % 8 == 0 ? 8 : totalBits % 8);
    if (validBitsInLastByte != expectedLastValid) {
        throw std::invalid_argument(
            "validBitsInLastByte (" + std::to_string(validBitsInLastByte) +
            ") does not match expected valid bit count (" + std::to_string(expectedLastValid) + ")."
        );
    }

    std::string bitString;
    bitString.reserve(totalBits);

    for (std::size_t byteIdx = 0; byteIdx < packedBytes.size(); ++byteIdx) {
        const uint8_t byteVal = packedBytes[byteIdx];
        // In the final byte, only unpack the valid bits; in all previous bytes, unpack all 8 bits
        const uint8_t bitsToExtract = (byteIdx == packedBytes.size() - 1) ? validBitsInLastByte : 8;

        for (uint8_t bitPos = 0; bitPos < bitsToExtract; ++bitPos) {
            // MSB-first: bit 0 in stream was placed at bit position 7 (0x80)
            const bool isOne = (byteVal & (1 << (7 - bitPos))) != 0;
            bitString.push_back(isOne ? '1' : '0');
        }
    }

    return bitString;
}
