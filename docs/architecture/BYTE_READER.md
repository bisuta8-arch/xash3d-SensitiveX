# Foundation ByteReader

**Status:** Initial implementation added; build and test execution still required.  
**Language:** C++20  
**Location:** `engine/foundation/byte_reader.hpp` and `engine/foundation/byte_reader.cpp`

## Purpose

`sx::foundation::ByteReader` provides bounded, read-only access to a byte buffer. It is the low-level input primitive for the independent GoldSrc MDL parser.

The reader does not:
- own or modify the supplied buffer;
- perform file I/O;
- cast raw bytes to native C++ structures;
- allocate memory based on file-provided values;
- interpret MDL-specific structures.

## Supported operations

- Read unsigned and signed 8-bit integers.
- Read unsigned and signed 16-bit little-endian integers.
- Read unsigned and signed 32-bit little-endian integers.
- Read 32-bit IEEE-754 floating-point bit patterns.
- Read a bounded byte span without copying.
- Query position, size, remaining bytes, and end-of-buffer state.
- Seek to an absolute position or skip a bounded number of bytes.

All multi-byte values are decoded explicitly as little-endian, independent of host byte order.

## Error behavior

Read operations return `ReadResult<T>`. A successful result has `ReadError::None`; an operation that requests more bytes than remain returns `ReadError::OutOfBounds`.

A failed read, seek, or skip does not change the current reader position. The caller must check the result before using its value.

The reader deliberately preserves floating-point bit patterns. Higher-level format validation must decide whether a decoded float is finite and meaningful.

## Example

```cpp
#include "foundation/byte_reader.hpp"

#include <cstddef>
#include <span>

void inspect(std::span<const std::byte> file_data)
{
    sx::foundation::ByteReader reader{file_data};

    const auto identifier = reader.read_bytes(4);
    if (!identifier)
        return;

    const auto version = reader.read_u32_le();
    if (!version)
        return;

    // Validate the identifier and version before parsing more fields.
}
```

## Tests

`tests/foundation/test_byte_reader.cpp` covers:
- little-endian signed and unsigned primitive reads;
- float32 bit decoding;
- reads at and beyond the buffer boundary;
- failed operations preserving the cursor;
- seeking and skipping;
- zero-length and ordinary byte slices.

The CMake target is `test_byte_reader`, registered with CTest as `foundation.byte_reader`.

## Next step

Implement an MDL-specific header reader on top of ByteReader only after the exact version-10 field layout has been independently verified. ByteReader itself remains format-agnostic.
