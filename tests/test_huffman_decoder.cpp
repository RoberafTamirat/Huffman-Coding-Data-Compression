#include "core/HuffmanDecoder.h"
#include "core/HuffmanEncoder.h"
#include "core/FrequencyAnalyzer.h"
#include "HuffmanTree.h"

#include <cassert>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {

std::string roundTrip(const std::string& input) {
    FrequencyAnalyzer analyzer(input);
    HuffmanTree tree;
    if (!analyzer.isEmpty()) {
        tree.buildTree(analyzer.getFrequencyVector());
    }

    HuffmanEncoder encoder(tree);
    const EncodedPayload payload = encoder.encode(input);

    HuffmanDecoder decoder;
    return decoder.decode(payload, tree);
}

void testEmptyInput() {
    assert(roundTrip("") == "");
    HuffmanDecoder decoder;
    assert(decoder.decode({}, 0, nullptr) == "");
    assert(decoder.decodeBitString("", nullptr) == "");
}

void testSingleCharacterInput() {
    assert(roundTrip("A") == "A");
    assert(roundTrip("zzzzzzzzzz") == "zzzzzzzzzz");
}

void testShortAndRepeatedText() {
    assert(roundTrip("hello") == "hello");
    assert(roundTrip("aaabbbccccddddd") == "aaabbbccccddddd");
}

void testSpacesPunctuationAndNumbers() {
    const std::string text = "Hello, World! 1234567890 -- (test) [a/b] {c:d}\t\n";
    assert(roundTrip(text) == text);
}

void testLongText() {
    std::string longText;
    for (int i = 0; i < 500; ++i) {
        longText += "Huffman coding compresses data losslessly! ";
    }
    assert(roundTrip(longText) == longText);
}

void testAllByteValues() {
    std::string binaryText;
    for (int b = 0; b < 256; ++b) {
        binaryText.push_back(static_cast<char>(b));
    }
    assert(roundTrip(binaryText) == binaryText);
}

void testInvalidInputsThrow() {
    HuffmanDecoder decoder;
    bool threw = false;
    try {
        (void)decoder.decode({0x80}, 0, nullptr);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
}

} // namespace

int main() {
    testEmptyInput();
    testSingleCharacterInput();
    testShortAndRepeatedText();
    testSpacesPunctuationAndNumbers();
    testLongText();
    testAllByteValues();
    testInvalidInputsThrow();

    std::cout << "All HuffmanDecoder tests passed!\n";
    return 0;
}
