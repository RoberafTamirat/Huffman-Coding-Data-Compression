# Huffman Encoding & Bit-Packing Subsystem Documentation

**Author:** Member 4: Mahlet Eyasu  
**Role:** Huffman Encoding & Bit-Packing Developer  
**Module:** `HuffmanEncoder` (`include/core/HuffmanEncoder.h`, `src/core/HuffmanEncoder.cpp`)  
**Group:** Group 7 — Design and Analysis of Algorithms (DAA)  
**Academic Year:** 2026  

---

## 1. Executive Summary

The `HuffmanEncoder` module forms the central encoding engine of the Group 7 Huffman Coding Data Compression pipeline. It bridges the prefix tree constructed by Member 3 (`HuffmanTree`) with the downstream modules: the desktop Graphical User Interface (Member 1) and the binary file handler and decoder (Member 5).

### Core Responsibilities:
1. **Recursive Tree Traversal:** Traverse the existing `HuffmanTree` / `HuffmanNode` binary tree using Depth-First Search (DFS) to generate optimal prefix binary codes.
2. **Branching Rules:** Assign bit `'0'` to all left branches and bit `'1'` to all right branches.
3. **Prefix Code Mapping:** Maintain an efficient character-to-binary-string lookup table (`std::unordered_map<char, std::string>`).
4. **Text-to-Bitstream Translation:** Transform input source text into an uncompressed binary sequence of `'0'`s and `'1'`s.
5. **MSB-First Bit-Packing:** Compact sequences of bit characters into physical 8-bit bytes (`uint8_t`), storing bits Most Significant Bit first.
6. **Padding & Valid Bit Tracking:** Accurately track `validBitsInLastByte` (1 to 8) and zero-pad unused trailing positions in the final byte.
7. **Edge Case Safety:** Gracefully handle empty input strings and single-character input trees.
8. **Lossless Verification & Testing:** Provide self-contained unpacking utilities (`unpackBits`) and automated unit test suites.

---

## 2. API Reference & Data Structures

### 2.1. EncodedPayload Structure

```cpp
struct EncodedPayload {
    std::vector<uint8_t> packedBytes; // Physical compressed bytes (MSB-first)
    std::string bitString;             // Binary string ("0101...") for GUI & verification
    std::size_t totalBits{0};          // Exact count of encoded bits
    uint8_t validBitsInLastByte{0};    // 1-8 (or 0 if empty)
};
```

- **`packedBytes`**: Contains the physical bytes resulting from packing 8 bits per byte. This is the compact representation saved to disk or transmitted across networks.
- **`bitString`**: Human-readable string of `'0'` and `'1'` characters used by Member 1's GUI controls and for debugging.
- **`totalBits`**: Total count of meaningful payload bits ($M$).
- **`validBitsInLastByte`**: Indicates how many bits in the last byte contain actual encoded data. The remaining $8 - \text{validBitsInLastByte}$ bits are zero-filled padding.

---

### 2.2. HuffmanEncoder Class API

```cpp
class HuffmanEncoder {
public:
    HuffmanEncoder() = default;
    explicit HuffmanEncoder(const HuffmanTree& tree);
    explicit HuffmanEncoder(const HuffmanNode* root);

    void clear() noexcept;
    void buildCodeTable(const HuffmanTree& tree);
    void buildCodeTable(const HuffmanNode* root);

    [[nodiscard]] std::string encodeToBitString(const std::string& text) const;
    [[nodiscard]] EncodedPayload packBits(const std::string& bitString) const;
    [[nodiscard]] EncodedPayload encode(const std::string& text) const;
    [[nodiscard]] EncodedPayload encode(const std::string& text, const HuffmanTree& tree);

    [[nodiscard]] const std::unordered_map<char, std::string>& getCodeTable() const noexcept;
    [[nodiscard]] std::string getCode(char ch) const;
    [[nodiscard]] bool hasCode(char ch) const noexcept;
    [[nodiscard]] bool isEmpty() const noexcept;
    [[nodiscard]] std::size_t getUniqueCharacterCount() const noexcept;

    // Static Unpacking Utility for Decoder Verification
    [[nodiscard]] static std::string unpackBits(
        const std::vector<uint8_t>& packedBytes,
        std::size_t totalBits,
        uint8_t validBitsInLastByte
    );

private:
    void generateCodesRecursive(const HuffmanNode* node, const std::string& currentCode);
    std::unordered_map<char, std::string> codeTable_;
};
```

---

## 3. Algorithmic Procedures

### 3.1. Recursive DFS Code Generation

The encoder performs a preorder Depth-First Search on the binary tree starting at `root`:

```text
Algorithm: GenerateCodes(node, currentCode)
Input: Pointer to HuffmanNode node, string currentCode
Output: Populated codeTable_

1. If node is null, return.
2. If node is a leaf (node->isLeaf() is true):
     codeTable_[node->character] = currentCode
     Return
3. If node->left is not null:
     GenerateCodes(node->left, currentCode + "0")
4. If node->right is not null:
     GenerateCodes(node->right, currentCode + "1")
```

#### Special Case: Single-Character Tree
When an input contains only one distinct character (e.g., `"AAAA"`), `HuffmanTree` creates a root node that is already a leaf node (`root->isLeaf() == true`). Since this node has neither left nor right branches, normal traversal cannot occur. The algorithm assigns this symbol the canonical 1-bit code `"0"`:
```cpp
if (root->isLeaf()) {
    codeTable_[root->character] = "0";
    return;
}
```

---

### 3.2. MSB-First Bit-Packing Scheme

Standard file systems allocate storage in whole 8-bit octets (bytes). The bitstream generated by Huffman coding must therefore be compacted:

```text
Bit stream:  1   0   1   1   0   0   1   0   |  1   1   0   [0   0   0   0   0]
Bit index:   0   1   2   3   4   5   6   7   |  0   1   2    3   4   5   6   7
Byte index:  [----------- Byte 0 -----------] |  [----------- Byte 1 -----------]
Hex value:   0xB2                            |  0xC0 (with 5 zero-padding bits)
Metadata:    totalBits = 11, validBitsInLastByte = 3
```

#### Mathematical Formulation:
For each bit $b_i \in \{'0', '1'\}$ at offset $k = (i \pmod 8)$ within byte $j = \lfloor i / 8 \rfloor$:
$$\text{byte}_j = \text{byte}_j \mid (\text{bitVal} \ll (7 - k))$$

Where:
- $\text{bitVal} = 1$ if $b_i = '1'$, else $0$.
- Bit $0$ of the stream is positioned at bit 7 ($0x80$ = most significant bit).
- Bit $7$ of the stream is positioned at bit 0 ($0x01$ = least significant bit).

#### Padding & Metadata:
- If $M \pmod 8 \ne 0$, the final byte contains $v = M \pmod 8$ valid bits and $8 - v$ zero-padding bits.
- `validBitsInLastByte` is set to $v$.
- If $M \pmod 8 == 0$ and $M > 0$, `validBitsInLastByte` is set to $8$.
- If $M == 0$ (empty input), `validBitsInLastByte` is set to $0$.

---

## 4. Decoder Integration & Avoiding Phantom Bits

When Member 5's Decoder reads compressed data, knowing when to stop is essential:

```
Encoded bits:     1  1  0  1
Packed byte:      1  1  0  1  0  0  0  0  (0xD0)
                              ^-- Padding zeros
```

If the decoder does not stop after 4 bits, it will treat the 4 trailing zero bits as tree traversal instructions (e.g. moving left 4 times), emitting **phantom trailing characters** that corrupt decompressed data!

To ensure 100% lossless fidelity:
1. The Encoder supplies `validBitsInLastByte` (or `totalBits`).
2. The Decoder reads only `validBitsInLastByte` bits from the final byte.
3. The included `HuffmanEncoder::unpackBits(...)` utility provides a reference implementation for Member 5.

---

## 5. Complexity Analysis

| Sub-Operation | Input Size | Time Complexity | Auxiliary Space Complexity |
| :--- | :--- | :---: | :---: |
| **Code Table Generation** | $K$ unique symbols ($K \le 256$) | $O(K)$ | $O(K)$ recursion & map |
| **Text-to-Bitstream** | $N$ input characters | $O(N)$ | $O(M)$ where $M \le 8N$ |
| **Bit-Packing** | $M$ bit characters | $O(M)$ | $O(\lceil M/8 \rceil)$ bytes |
| **Bit-Unpacking** | $B$ bytes ($B = \lceil M/8 \rceil$) | $O(M)$ | $O(M)$ bit string |
| **Total Pipeline** | Text length $N$, $K$ unique | $O(N + K)$ | $O(N)$ |

---

## 6. Verification and Automated Testing

A dedicated test suite has been implemented in [`tests/test_huffman_encoder.cpp`](file:///c:/Users/LEO/OneDrive/Documents/mahi/Huffman-Coding-Data-Compression/tests/test_huffman_encoder.cpp) covering **11 distinct verification scenarios**:

| # | Test Function | Target Verified | Invariants Checked |
| :-: | :--- | :--- | :--- |
| 1 | `testEmptyInput` | `""` empty string | 0 bits, empty byte vector, 0 valid bits, empty unpack |
| 2 | `testSingleCharacterTree` | Single leaf `'A'` | Assigns code `"0"`, encodes `"AAAA"` $\to$ `"0000"`, validBits = 4 |
| 3 | `testMultipleCharactersAndBranching` | 3-node custom tree | Left = `'0'`, Right = `'1'`, correct prefix concatenation |
| 4 | `testPrefixFreeProperty` | 4-level binary tree | For all $x \ne y$, $\text{code}(x)$ is not a prefix of $\text{code}(y)$ |
| 5 | `testMSBFirstBytePacking` | Bit patterns (e.g. `0x80`, `0x01`, `0xAA`) | Exact bit-shifting alignment to byte positions |
| 6 | `testPaddingAndValidBitsInLastByte` | Bit lengths 1, 2, 5, 7, 8, 9 | Correct byte counts and exact `validBitsInLastByte` values |
| 7 | `testUnpackingCorrectness` | 14 diverse bit sequences | 100% bit-exact roundtrip: $\text{unpack}(\text{pack}(S)) == S$ |
| 8 | `testUnknownCharacterException` | Missing characters | Throws `std::invalid_argument` / `std::out_of_range` |
| 9 | `testInvalidBitStringException` | Characters $\ne$ `'0'`, `'1'` | Throws `std::invalid_argument` with clear diagnostic message |
| 10 | `testUnpackMetadataValidation` | Mismatched metadata | Throws `std::invalid_argument` on corrupt payload size |
| 11 | `testClearAndRebuild` | State reset | Verifies clean purge of previous codes and tables |

---

## 7. Conclusion

The `HuffmanEncoder` module fulfills all 10 designated Member 4 requirements. It strictly reuses the existing `HuffmanNode` and `HuffmanTree` interfaces, enforces MSB-first packing with exact padding tracking, provides comprehensive error handling, and integrates cleanly into the CMake build system alongside Member 2's `FrequencyAnalyzer`.
