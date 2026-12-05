#include "core/FileHandler.h"
#include "core/FrequencyAnalyzer.h"
#include "core/HuffmanEncoder.h"
#include "HuffmanTree.h"

#include <cassert>
#include <cstdio>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

void verifyFileRoundTrip(const std::string& content, const std::string& tag) {
    const std::string inputPath = "test_" + tag + "_in.txt";
    const std::string compPath = "test_" + tag + ".huff";
    const std::string outputPath = "test_" + tag + "_out.txt";

    FileHandler fh;
    fh.writeTextFile(inputPath, content);
    const std::string readBack = fh.readTextFile(inputPath);
    assert(readBack == content);

    FrequencyAnalyzer analyzer(readBack);
    HuffmanTree tree;
    if (!analyzer.isEmpty()) {
        tree.buildTree(analyzer.getFrequencyVector());
    }

    HuffmanEncoder encoder(tree);
    const EncodedPayload payload = encoder.encode(readBack);

    fh.saveCompressedFile(compPath, analyzer.getFrequencyVector(), payload);

    const std::string decompressed = fh.decompressFile(compPath, outputPath);
    assert(decompressed == content);
    assert(fh.readTextFile(outputPath) == content);

    std::remove(inputPath.c_str());
    std::remove(compPath.c_str());
    std::remove(outputPath.c_str());
}

void testInvalidCompressedFile() {
    const std::string badPath = "test_bad.huff";
    FileHandler fh;
    fh.writeTextFile(badPath, "NOT_A_HUFF_FILE");

    bool threw = false;
    try {
        (void)fh.loadCompressedFile(badPath);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);
    std::remove(badPath.c_str());
}

} // namespace

int main() {
    verifyFileRoundTrip("", "empty");
    verifyFileRoundTrip("X", "single_char");
    verifyFileRoundTrip("aaaaaaaaaaaa", "repeated");
    verifyFileRoundTrip("Short text.", "short");
    verifyFileRoundTrip("Spaces, punctuation! 1234567890?\n\tNext line.", "mixed");

    std::string longText;
    for (int i = 0; i < 300; ++i) {
        longText += "Line " + std::to_string(i) + ": Huffman file round-trip test.\n";
    }
    verifyFileRoundTrip(longText, "long");

    std::string allBytes;
    for (int b = 0; b < 256; ++b) {
        allBytes.push_back(static_cast<char>(b));
    }
    verifyFileRoundTrip(allBytes, "all_bytes");

    testInvalidCompressedFile();

    std::cout << "All FileHandler tests passed!\n";
    return 0;
}
