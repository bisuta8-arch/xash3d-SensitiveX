# SensitiveX Binary Reader

**Status:** Proposed architecture  
**Scope:** Safe, platform-independent reading of binary model files  
**Initial consumer:** GoldSrc Studio Model v10 (IDST, version 10) parser  
**Implementation status:** Not yet implemented

## 1. Purpose

The Binary Reader provides a small, reusable interface for reading structured binary data without exposing file-format parsing to platform-specific I/O details.

Its first consumer will be the GoldSrc MDL v10 loader. The reader is not an MDL parser: it knows how to read bytes, integers, floating-point values, and bounded byte ranges, but it does not interpret MDL structures.

## 2. Design Requirements

- Read from an immutable byte buffer.
- Use explicit little-endian decoding for multi-byte values.
- Check every read against the available buffer size.
- Reject invalid offsets, lengths, and arithmetic overflow before accessing memory.
- Never assume input is aligned.
- Never rely on host endianness.
- Return explicit errors; do not silently substitute zero values.
- Avoid unbounded string reads and implicit null-termination assumptions.
- Be testable without a window, renderer, game engine, or platform-specific graphics API.

## 3. Ownership and Lifetime

The initial reader should be a non-owning view over an immutable byte buffer.

The caller owns the underlying storage and must keep it alive and unchanged for the reader's lifetime. The reader must not free, resize, or modify that storage.

A future owning file/resource layer may load bytes from disk and then create a reader view over the resulting buffer. File I/O is outside this component's responsibility.

## 4. Conceptual Interface

The following operations define the required behavior. The implementation language is confirmed as C++20; exact public type names and signatures will be finalized against the repository's coding conventions before code is added.

- Initialize a reader from a byte buffer and its size.
- Query total size and current cursor position.
- Read u8, i16, u16, i32, u32, and IEEE-754 f32.
- Read an exact number of bytes into caller-provided storage or return a bounded byte view.
- Read a fixed-length string without reading beyond its declared field.
- Seek to an absolute offset after validating it.
- Skip a byte count after validating it.
- Read a value at an explicit offset without changing the sequential cursor, if required by the parser.

All multi-byte numeric values in the initial MDL path are decoded as little-endian, independently of the host CPU's byte order.

C++20 implementation guidance:
- Use `std::byte` for raw byte storage and `std::span<const std::byte>` for bounded, non-owning input views where suitable.
- Use fixed-width integer types from `<cstdint>`.
- Use `std::endian` from `<bit>` to describe host byte order, but keep decoding explicitly little-endian rather than relying on host layout.
- Use `std::bit_cast` for bit-preserving conversion from a decoded 32-bit word to `float`; verify `sizeof(float) == 4` and `std::numeric_limits<float>::is_iec559` at compile time for the supported build.
- Do not reinterpret unaligned input as pointers to integer or structure types.
- Do not use C++23 `std::expected`; the initial error/result contract must remain compatible with the selected C++20 standard.

Floating-point decoding must preserve the bit pattern and must not use unsafe pointer casts or assume alignment. If the required IEEE-754 binary32 representation is unavailable, report an explicit unsupported-platform/build error.

## 5. Bounds and Overflow Rules

For a buffer of size N, a range beginning at offset O with length L is valid only when:

- O is not greater than N; and
- L is not greater than N - O.

The implementation must use this subtraction-based check rather than evaluating O + L first, because the addition could overflow.

Counts multiplied by element sizes must be checked before multiplication. Nested ranges and offset tables must be validated independently. A successful read of one field does not imply that related offsets or counts are valid.

Zero-length reads may be accepted when the offset is within the buffer, including exactly at the end. Seeking to the end is valid; reading a non-zero number of bytes from the end is not.

## 6. String Rules

String operations must always receive an explicit maximum length or fixed field length.

- Fixed-size fields must never read past their field boundary.
- Null termination must be handled only when the format specifies it.
- A missing terminator inside a fixed-size field must not trigger an out-of-bounds scan.
- The reader should expose raw bytes; text encoding and display policy belong to a higher layer.

## 7. Error Model

Operations must return an explicit success/error result. The error model should distinguish at least:

- invalid reader or missing buffer;
- out-of-bounds read;
- invalid seek or skip;
- invalid range or arithmetic overflow;
- unsupported numeric representation;
- invalid argument.

Errors should include the operation and relevant offset/length where practical. The reader must not continue with partially initialized output as if the read succeeded.

## 8. MDL Parser Boundary

The MDL parser is responsible for format semantics, including:

- validating IDST and version 10;
- interpreting header fields and offsets;
- validating structure counts and referenced ranges;
- checking relationships between bones, body parts, meshes, textures, skins, and sequences;
- reporting unsupported or malformed MDL data.

The Binary Reader is responsible only for safe byte access and primitive decoding. It must not contain GoldSrc-specific structure definitions or rendering code.

## 9. Test Strategy

Unit tests must run without graphics or engine initialization and cover:

1. Reading each supported integer width from known byte sequences.
2. Correct little-endian decoding.
3. Floating-point bit decoding using known representations.
4. Reads at the beginning, middle, and exact end of a buffer.
5. Truncated input for every read width.
6. Invalid seeks and skips.
7. Zero-length and boundary ranges.
8. Very large offsets and lengths.
9. Count-times-element-size overflow checks.
10. Fixed-size strings with and without a terminator.
11. Unaligned input addresses.
12. Ensuring failed reads do not expose partially valid output.

Tests should include both valid fixtures and deliberately malformed byte buffers. Sanitizer-enabled builds should be used where available.

## 10. Proposed Implementation Sequence

1. Confirm the repository's C++20 compiler configuration and coding conventions.
2. Define the public reader and error types in Foundation-compatible C++20 form.
3. Implement bounded byte access and cursor operations.
4. Implement explicit little-endian integer decoding.
5. Implement safe floating-point decoding.
6. Add unit tests and malformed-input tests.
7. Integrate the reader into the MDL header parser only after the tests pass.

## 11. Non-Goals

The Binary Reader does not load files from disk, parse complete MDL structures, decode GoldSrc textures, decompress animation data, render models, or modify source files. Those responsibilities belong to separate systems.

## 12. Status and Next Decision

This document specifies planned behavior only. No Binary Reader code is claimed to exist yet.

Before implementation, establish the minimal Waf build and test configuration, then define the smallest C++20 API consistent with Foundation. The repository currently contains planning documents and a patch, not an integrated Waf build or the Binary Reader implementation. Do not introduce a new dependency or an unnecessary abstraction.
