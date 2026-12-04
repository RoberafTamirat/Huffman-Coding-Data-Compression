#include "core/HuffmanDecoder.h"

#include <cstddef>
#include <stdexcept>

#include "HuffmanNode.h"
#include "HuffmanTree.h"

std::string HuffmanDecoder::decode(const EncodedPayload& payload,
                                   const HuffmanTree& tree) const {
    return decode(payload.packedBytes, payload.validBitsInLastByte, tree.getRoot());
}

std::string HuffmanDecoder::decode(const std::vector<uint8_t>& packedBytes,
                                   uint8_t validBitsInLastByte,
                                   const HuffmanTree& tree) const {
    return decode(packedBytes, validBitsInLastByte, tree.getRoot());
}

std::string HuffmanDecoder::decode(const std::vector<uint8_t>& packedBytes,
                                   uint8_t validBitsInLastByte,
                                   const HuffmanNode* root) const {
    if (packedBytes.empty()) {
        if (validBitsInLastByte != 0) {
            throw std::invalid_argument("HuffmanDecoder::decode: validBitsInLastByte must be 0 when packedBytes is empty.");
        }
        return "";
    }

    if (validBitsInLastByte == 0 || validBitsInLastByte > 8) {
        throw std::invalid_argument("HuffmanDecoder::decode: validBitsInLastByte must be between 1 and 8 for non-empty payloads.");
    }

    if (root == nullptr) {
        throw std::invalid_argument("HuffmanDecoder::decode: Huffman tree root cannot be null for non-empty payloads.");
    }

    const std::size_t totalBits =
        (packedBytes.size() - 1) * 8 + static_cast<std::size_t>(validBitsInLastByte);

    std::string decoded;
    decoded.reserve(totalBits);

    // Single-character tree: every valid bit represents one occurrence of root->character.
    if (root->isLeaf()) {
        decoded.assign(totalBits, root->character);
        return decoded;
    }

    const HuffmanNode* current = root;
    for (std::size_t byteIdx = 0; byteIdx < packedBytes.size(); ++byteIdx) {
        const uint8_t byte = packedBytes[byteIdx];
        const uint8_t bitsInThisByte =
            (byteIdx + 1 == packedBytes.size()) ? validBitsInLastByte : 8;

        for (uint8_t bitOffset = 0; bitOffset < bitsInThisByte; ++bitOffset) {
            const bool isOne = ((byte >> (7 - bitOffset)) & 0x01) != 0;
            current = isOne ? current->right : current->left;

            if (current == nullptr) {
                throw std::runtime_error("HuffmanDecoder::decode: encountered null branch during tree traversal.");
            }

            if (current->isLeaf()) {
                decoded.push_back(current->character);
                current = root;
            }
        }
    }

    if (current != root) {
        throw std::runtime_error("HuffmanDecoder::decode: truncated bitstream ended mid-code.");
    }

    return decoded;
}

std::string HuffmanDecoder::decodeBitString(const std::string& bitString,
                                            const HuffmanNode* root) const {
    if (bitString.empty()) {
        return "";
    }

    if (root == nullptr) {
        throw std::invalid_argument("HuffmanDecoder::decodeBitString: Huffman tree root cannot be null for non-empty bitString.");
    }

    if (root->isLeaf()) {
        for (char bit : bitString) {
            if (bit != '0' && bit != '1') {
                throw std::invalid_argument("HuffmanDecoder::decodeBitString: invalid character in bitString.");
            }
        }
        return std::string(bitString.size(), root->character);
    }

    std::string decoded;
    const HuffmanNode* current = root;

    for (char bit : bitString) {
        if (bit == '0') {
            current = current->left;
        } else if (bit == '1') {
            current = current->right;
        } else {
            throw std::invalid_argument("HuffmanDecoder::decodeBitString: invalid character in bitString.");
        }

        if (current == nullptr) {
            throw std::runtime_error("HuffmanDecoder::decodeBitString: encountered null branch during tree traversal.");
        }

        if (current->isLeaf()) {
            decoded.push_back(current->character);
            current = root;
        }
    }

    if (current != root) {
        throw std::runtime_error("HuffmanDecoder::decodeBitString: truncated bitString ended mid-code.");
    }

    return decoded;
}
