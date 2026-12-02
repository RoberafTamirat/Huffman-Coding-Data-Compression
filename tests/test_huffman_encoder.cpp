/**
 * @file test_huffman_encoder.cpp
 * @brief Comprehensive automated unit tests for HuffmanEncoder module.
 * @author Member 4: Mahlet Eyasu (Role: Huffman Encoding & Bit-Packing Engine)
 * @group Group 7 - Design and Analysis of Algorithms (DAA)
 */

#if __has_include("core/HuffmanEncoder.h")
    #include "core/HuffmanEncoder.h"
#elif __has_include("HuffmanEncoder.h")
    #include "HuffmanEncoder.h"
#else
    #include "../include/core/HuffmanEncoder.h"
#endif

#if __has_include("../HuffmanNode.h")
    #include "../HuffmanNode.h"
#elif __has_include("HuffmanNode.h")
    #include "HuffmanNode.h"
#endif

#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <stdexcept>
#include <cstdint>
#include <cassert>

// Self-contained test runner counters and assertion macros
static int g_testsRun = 0;
static int g_testsPassed = 0;
static int g_testsFailed = 0;

#define RUN_TEST(testFunc) \
    do { \
        ++g_testsRun; \
        std::cout << "[RUNNING] " << #testFunc << "... "; \
        try { \
            testFunc(); \
            ++g_testsPassed; \
            std::cout << "PASSED\n"; \
        } catch (const std::exception& e) { \
            ++g_testsFailed; \
            std::cout << "FAILED: " << e.what() << "\n"; \
        } catch (...) { \
            ++g_testsFailed; \
            std::cout << "FAILED (Unknown exception)\n"; \
        } \
    } while (0)

#define ASSERT_TRUE(cond) \
    do { \
        if (!(cond)) { \
            throw std::runtime_error("Assertion failed: " #cond " at line " + std::to_string(__LINE__)); \
        } \
    } while (0)

#define ASSERT_FALSE(cond) \
    do { \
        if (cond) { \
            throw std::runtime_error("Assertion failed: NOT(" #cond ") at line " + std::to_string(__LINE__)); \
        } \
    } while (0)

#define ASSERT_EQ(actual, expected) \
    do { \
        if ((actual) != (expected)) { \
            std::ostringstream ss; \
            ss << "Expected " #actual " == " #expected " but got (" << (actual) \
               << ") at line " << __LINE__; \
            throw std::runtime_error(ss.str()); \
        } \
    } while (0)

// =============================================================================
// Unit Test Cases
// =============================================================================

/**
 * @brief Test 1: Empty input string and default state.
 */
void testEmptyInput() {
    HuffmanEncoder encoder;
    ASSERT_TRUE(encoder.isEmpty());
    ASSERT_EQ(encoder.getUniqueCharacterCount(), 0);

    // Encoding empty text with empty encoder
    EncodedPayload payload = encoder.encode("");
    ASSERT_EQ(payload.bitString, "");
    ASSERT_EQ(payload.totalBits, 0);
    ASSERT_EQ(payload.validBitsInLastByte, 0);
    ASSERT_TRUE(payload.packedBytes.empty());

    // Packing empty bit string
    EncodedPayload packResult = encoder.packBits("");
    ASSERT_EQ(packResult.bitString, "");
    ASSERT_EQ(packResult.totalBits, 0);
    ASSERT_EQ(packResult.validBitsInLastByte, 0);
    ASSERT_TRUE(packResult.packedBytes.empty());

    // Unpacking empty payload
    std::string unpacked = HuffmanEncoder::unpackBits({}, 0, 0);
    ASSERT_EQ(unpacked, "");
}

/**
 * @brief Test 2: Single-character tree assigns canonical code "0".
 */
void testSingleCharacterTree() {
    // Tree consisting of a single leaf node 'A'
    HuffmanNode singleLeaf('A', 10);

    HuffmanEncoder encoder;
    encoder.buildCodeTable(&singleLeaf);

    ASSERT_FALSE(encoder.isEmpty());
    ASSERT_EQ(encoder.getUniqueCharacterCount(), 1);
    ASSERT_TRUE(encoder.hasCode('A'));
    ASSERT_EQ(encoder.getCode('A'), "0");

    // Encode text containing repeated single character
    std::string bitStr = encoder.encodeToBitString("AAAA");
    ASSERT_EQ(bitStr, "0000");

    EncodedPayload payload = encoder.encode("AAAA");
    ASSERT_EQ(payload.bitString, "0000");
    ASSERT_EQ(payload.totalBits, 4);
    ASSERT_EQ(payload.validBitsInLastByte, 4);
    ASSERT_EQ(payload.packedBytes.size(), 1);
    // 4 bits of '0' padded with 4 zeros: 0b00000000 = 0x00
    ASSERT_EQ(payload.packedBytes[0], 0x00);

    // Unpack roundtrip
    std::string unpacked = HuffmanEncoder::unpackBits(
        payload.packedBytes, payload.totalBits, payload.validBitsInLastByte
    );
    ASSERT_EQ(unpacked, "0000");
}

/**
 * @brief Test 3: Multiple characters and Left=0, Right=1 code generation.
 */
void testMultipleCharactersAndBranching() {
    // Construct deterministic test tree:
    //               root (10)
    //              /         \
    //           [0]           [1]
    //         'A' (5)      parentBC (5)
    //                      /          \
    //                    [0]          [1]
    //                  'B' (3)      'C' (2)
    HuffmanNode nodeA('A', 5);
    HuffmanNode nodeB('B', 3);
    HuffmanNode nodeC('C', 2);

    HuffmanNode parentBC('\0', 5);
    parentBC.left = &nodeB;
    parentBC.right = &nodeC;

    HuffmanNode root('\0', 10);
    root.left = &nodeA;
    root.right = &parentBC;

    HuffmanEncoder encoder(&root);

    ASSERT_EQ(encoder.getUniqueCharacterCount(), 3);

    // Left branch -> '0', Right branch -> '1'
    ASSERT_EQ(encoder.getCode('A'), "0");
    ASSERT_EQ(encoder.getCode('B'), "10");
    ASSERT_EQ(encoder.getCode('C'), "11");

    // Encode strings
    ASSERT_EQ(encoder.encodeToBitString("A"), "0");
    ASSERT_EQ(encoder.encodeToBitString("B"), "10");
    ASSERT_EQ(encoder.encodeToBitString("C"), "11");
    ASSERT_EQ(encoder.encodeToBitString("ABC"), "01011");
    ASSERT_EQ(encoder.encodeToBitString("CAB"), "11010");
    ASSERT_EQ(encoder.encodeToBitString("BBA"), "10100");
}

/**
 * @brief Test 4: Prefix-free mathematical property of generated codes.
 */
void testPrefixFreeProperty() {
    // Multi-level binary tree with 4 symbols:
    //                 root
    //               /      \
    //             'A'     p1
    //                    /  \
    //                  'B'   p2
    //                       /  \
    //                     'C'  'D'
    HuffmanNode a('A', 8);
    HuffmanNode b('B', 4);
    HuffmanNode c('C', 2);
    HuffmanNode d('D', 1);

    HuffmanNode p2('\0', 3);
    p2.left = &c;
    p2.right = &d;

    HuffmanNode p1('\0', 7);
    p1.left = &b;
    p1.right = &p2;

    HuffmanNode root('\0', 15);
    root.left = &a;
    root.right = &p1;

    HuffmanEncoder encoder(&root);

    const auto& table = encoder.getCodeTable();
    for (const auto& [ch1, code1] : table) {
        for (const auto& [ch2, code2] : table) {
            if (ch1 != ch2) {
                // code1 must not be a prefix of code2
                if (code2.size() >= code1.size()) {
                    ASSERT_FALSE(code2.substr(0, code1.size()) == code1);
                }
            }
        }
    }
}

/**
 * @brief Test 5: MSB-first byte packing verification.
 */
void testMSBFirstBytePacking() {
    HuffmanEncoder encoder;

    // Pattern 1: Bit 0 is '1', bits 1-7 are '0' -> 0b10000000 = 0x80
    EncodedPayload p1 = encoder.packBits("10000000");
    ASSERT_EQ(p1.packedBytes.size(), 1);
    ASSERT_EQ(p1.packedBytes[0], 0x80);
    ASSERT_EQ(p1.validBitsInLastByte, 8);

    // Pattern 2: Bits 0-6 are '0', bit 7 is '1' -> 0b00000001 = 0x01
    EncodedPayload p2 = encoder.packBits("00000001");
    ASSERT_EQ(p2.packedBytes.size(), 1);
    ASSERT_EQ(p2.packedBytes[0], 0x01);
    ASSERT_EQ(p2.validBitsInLastByte, 8);

    // Pattern 3: High nibble all 1s -> 0b11110000 = 0xF0
    EncodedPayload p3 = encoder.packBits("11110000");
    ASSERT_EQ(p3.packedBytes.size(), 1);
    ASSERT_EQ(p3.packedBytes[0], 0xF0);
    ASSERT_EQ(p3.validBitsInLastByte, 8);

    // Pattern 4: Alternating bits -> 0b10101010 = 0xAA
    EncodedPayload p4 = encoder.packBits("10101010");
    ASSERT_EQ(p4.packedBytes.size(), 1);
    ASSERT_EQ(p4.packedBytes[0], 0xAA);
    ASSERT_EQ(p4.validBitsInLastByte, 8);

    // Pattern 5: Exactly 16 bits (two bytes) -> 0b11111111 0b00000000 = [0xFF, 0x00]
    EncodedPayload p5 = encoder.packBits("1111111100000000");
    ASSERT_EQ(p5.packedBytes.size(), 2);
    ASSERT_EQ(p5.packedBytes[0], 0xFF);
    ASSERT_EQ(p5.packedBytes[1], 0x00);
    ASSERT_EQ(p5.validBitsInLastByte, 8);
}

/**
 * @brief Test 6: Padding and validBitsInLastByte tracking for arbitrary bit lengths.
 */
void testPaddingAndValidBitsInLastByte() {
    HuffmanEncoder encoder;

    // 1 bit: "1" -> byte 0x80, validBits=1
    EncodedPayload p1 = encoder.packBits("1");
    ASSERT_EQ(p1.packedBytes.size(), 1);
    ASSERT_EQ(p1.packedBytes[0], 0x80);
    ASSERT_EQ(p1.totalBits, 1);
    ASSERT_EQ(p1.validBitsInLastByte, 1);

    // 2 bits: "11" -> byte 0xC0, validBits=2
    EncodedPayload p2 = encoder.packBits("11");
    ASSERT_EQ(p2.packedBytes.size(), 1);
    ASSERT_EQ(p2.packedBytes[0], 0xC0);
    ASSERT_EQ(p2.totalBits, 2);
    ASSERT_EQ(p2.validBitsInLastByte, 2);

    // 5 bits: "10110" -> byte 0b10110000 = 0xB0, validBits=5
    EncodedPayload p5 = encoder.packBits("10110");
    ASSERT_EQ(p5.packedBytes.size(), 1);
    ASSERT_EQ(p5.packedBytes[0], 0xB0);
    ASSERT_EQ(p5.totalBits, 5);
    ASSERT_EQ(p5.validBitsInLastByte, 5);

    // 7 bits: "1111111" -> byte 0b11111110 = 0xFE, validBits=7
    EncodedPayload p7 = encoder.packBits("1111111");
    ASSERT_EQ(p7.packedBytes.size(), 1);
    ASSERT_EQ(p7.packedBytes[0], 0xFE);
    ASSERT_EQ(p7.totalBits, 7);
    ASSERT_EQ(p7.validBitsInLastByte, 7);

    // 9 bits: "111111111" -> [0xFF, 0x80], totalBits=9, validBits=1
    EncodedPayload p9 = encoder.packBits("111111111");
    ASSERT_EQ(p9.packedBytes.size(), 2);
    ASSERT_EQ(p9.packedBytes[0], 0xFF);
    ASSERT_EQ(p9.packedBytes[1], 0x80);
    ASSERT_EQ(p9.totalBits, 9);
    ASSERT_EQ(p9.validBitsInLastByte, 1);
}

/**
 * @brief Test 7: Unpacking correctness roundtrip across diverse bit sequences.
 */
void testUnpackingCorrectness() {
    HuffmanEncoder encoder;

    const std::vector<std::string> testCases = {
        "0",
        "1",
        "00",
        "11",
        "01",
        "10",
        "101",
        "01010",
        "11111111",
        "111111110",
        "1010101010101010",
        "11001100110011001",
        "000000000000000000000001",
        "10110100110101011010010111101001010101"
    };

    for (const auto& originalBits : testCases) {
        EncodedPayload payload = encoder.packBits(originalBits);
        std::string unpacked = HuffmanEncoder::unpackBits(
            payload.packedBytes, payload.totalBits, payload.validBitsInLastByte
        );
        ASSERT_EQ(unpacked, originalBits);
    }
}

/**
 * @brief Test 8: Unknown characters throw std::invalid_argument or std::out_of_range.
 */
void testUnknownCharacterException() {
    HuffmanNode nodeA('A', 5);
    HuffmanNode nodeB('B', 5);
    HuffmanNode root('\0', 10);
    root.left = &nodeA;
    root.right = &nodeB;

    HuffmanEncoder encoder(&root);

    // 'A' and 'B' exist
    ASSERT_TRUE(encoder.hasCode('A'));
    ASSERT_TRUE(encoder.hasCode('B'));
    ASSERT_FALSE(encoder.hasCode('C'));

    // getCode on unknown character throws out_of_range
    bool caughtOutOfRange = false;
    try {
        encoder.getCode('C');
    } catch (const std::out_of_range&) {
        caughtOutOfRange = true;
    }
    ASSERT_TRUE(caughtOutOfRange);

    // encode on text with unknown character throws invalid_argument
    bool caughtInvalidArgument = false;
    try {
        encoder.encodeToBitString("ABAC");
    } catch (const std::invalid_argument&) {
        caughtInvalidArgument = true;
    }
    ASSERT_TRUE(caughtInvalidArgument);
}

/**
 * @brief Test 9: Invalid bit strings containing characters other than '0' and '1'.
 */
void testInvalidBitStringException() {
    HuffmanEncoder encoder;

    // Contains '2'
    bool caught2 = false;
    try {
        encoder.packBits("0101201");
    } catch (const std::invalid_argument&) {
        caught2 = true;
    }
    ASSERT_TRUE(caught2);

    // Contains letter 'a'
    bool caughtLetter = false;
    try {
        encoder.packBits("010a01");
    } catch (const std::invalid_argument&) {
        caughtLetter = true;
    }
    ASSERT_TRUE(caughtLetter);

    // Contains whitespace
    bool caughtSpace = false;
    try {
        encoder.packBits("01 01");
    } catch (const std::invalid_argument&) {
        caughtSpace = true;
    }
    ASSERT_TRUE(caughtSpace);
}

/**
 * @brief Test 10: Unpack invalid metadata exception handling.
 */
void testUnpackMetadataValidation() {
    // Vector size mismatch
    bool caughtSizeMismatch = false;
    try {
        // totalBits=16 expects 2 bytes, but 1 byte supplied
        HuffmanEncoder::unpackBits({0xFF}, 16, 8);
    } catch (const std::invalid_argument&) {
        caughtSizeMismatch = true;
    }
    ASSERT_TRUE(caughtSizeMismatch);

    // validBitsInLastByte mismatch
    bool caughtValidMismatch = false;
    try {
        // totalBits=9 expects validBitsInLastByte=1, but 5 supplied
        HuffmanEncoder::unpackBits({0xFF, 0x80}, 9, 5);
    } catch (const std::invalid_argument&) {
        caughtValidMismatch = true;
    }
    ASSERT_TRUE(caughtValidMismatch);
}

/**
 * @brief Test 11: Clear and rebuild state.
 */
void testClearAndRebuild() {
    HuffmanNode nodeA('A', 5);
    HuffmanEncoder encoder(&nodeA);

    ASSERT_FALSE(encoder.isEmpty());
    ASSERT_EQ(encoder.getUniqueCharacterCount(), 1);

    encoder.clear();
    ASSERT_TRUE(encoder.isEmpty());
    ASSERT_EQ(encoder.getUniqueCharacterCount(), 0);

    // Rebuild with different tree
    HuffmanNode nodeB('B', 10);
    encoder.buildCodeTable(&nodeB);
    ASSERT_FALSE(encoder.isEmpty());
    ASSERT_TRUE(encoder.hasCode('B'));
    ASSERT_FALSE(encoder.hasCode('A'));
}

// =============================================================================
// Main Test Runner
// =============================================================================

int main() {
    std::cout << "=========================================================\n";
    std::cout << " HuffmanEncoder Unit Test Suite (Member 4 - Mahlet Eyasu)\n";
    std::cout << " Group 7 - Design and Analysis of Algorithms (DAA)\n";
    std::cout << "=========================================================\n";

    RUN_TEST(testEmptyInput);
    RUN_TEST(testSingleCharacterTree);
    RUN_TEST(testMultipleCharactersAndBranching);
    RUN_TEST(testPrefixFreeProperty);
    RUN_TEST(testMSBFirstBytePacking);
    RUN_TEST(testPaddingAndValidBitsInLastByte);
    RUN_TEST(testUnpackingCorrectness);
    RUN_TEST(testUnknownCharacterException);
    RUN_TEST(testInvalidBitStringException);
    RUN_TEST(testUnpackMetadataValidation);
    RUN_TEST(testClearAndRebuild);

    std::cout << "=========================================================\n";
    std::cout << " Test Summary: " << g_testsPassed << "/" << g_testsRun << " passed";
    if (g_testsFailed > 0) {
        std::cout << " (" << g_testsFailed << " FAILED)";
    }
    std::cout << "\n=========================================================\n";

    return (g_testsFailed == 0) ? 0 : 1;
}
