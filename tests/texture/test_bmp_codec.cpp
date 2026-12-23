#include "texture/bmp_codec.hpp"

#include <algorithm>
#include <iostream>
#include <utility>

using namespace sx::texture;

namespace {
void print_pixels(const char* label, const std::vector<Rgba8>& expected,
    const std::vector<Rgba8>& actual) {
    std::cerr << label << " expected=" << expected.size()
              << " actual=" << actual.size() << '\n';
    const auto count = std::min(expected.size(), actual.size());
    for (std::size_t i = 0; i < count; ++i) {
        const auto& e = expected[i];
        const auto& a = actual[i];
        if (e != a) {
            std::cerr << "pixel[" << i << "] expected=("
                      << static_cast<int>(e.r) << ',' << static_cast<int>(e.g) << ','
                      << static_cast<int>(e.b) << ',' << static_cast<int>(e.a)
                      << ") actual=(" << static_cast<int>(a.r) << ','
                      << static_cast<int>(a.g) << ',' << static_cast<int>(a.b)
                      << ',' << static_cast<int>(a.a) << ")\n";
        }
    }
}

bool bmp_round_trip_24_and_32_bit() {
    ImageData source{};
    source.width = 2;
    source.height = 2;
    source.pixels = {
        {255, 0, 0, 255}, {0, 255, 0, 128},
        {0, 0, 255, 64}, {255, 255, 255, 0}
    };

    const auto encoded24 = encode_bmp(source, 24);
    if (!encoded24) { std::cerr << "24-bit encode error=" << static_cast<int>(encoded24.error) << '\n'; return false; }
    if (encoded24.bytes.size() != 70U) { std::cerr << "24-bit size=" << encoded24.bytes.size() << '\n'; return false; }
    const auto decoded24 = decode_bmp(encoded24.bytes);
    if (!decoded24) { std::cerr << "24-bit decode error=" << static_cast<int>(decoded24.error) << '\n'; return false; }
    if (decoded24.image.width != 2 || decoded24.image.height != 2) { std::cerr << "24-bit dimensions mismatch\n"; return false; }
    if (decoded24.image.pixels[0] != Rgba8{255, 0, 0, 255}) { std::cerr << "24-bit pixel 0 mismatch\n"; return false; }
    if (decoded24.image.pixels[1] != Rgba8{0, 255, 0, 255}) { std::cerr << "24-bit pixel 1 mismatch\n"; return false; }

    const auto encoded32 = encode_bmp(source, 32);
    if (!encoded32) { std::cerr << "32-bit encode error=" << static_cast<int>(encoded32.error) << '\n'; return false; }
    const auto decoded32 = decode_bmp(encoded32.bytes);
    if (!decoded32) { std::cerr << "32-bit decode error=" << static_cast<int>(decoded32.error) << '\n'; return false; }
    if (decoded32.image.pixels != source.pixels) {
        print_pixels("32-bit pixels mismatch", source.pixels, decoded32.image.pixels);
        return false;
    }
    return true;
}

bool handles_row_padding_and_top_down_images() {
    ImageData source{};
    source.width = 1;
    source.height = 2;
    source.pixels = {{10, 20, 30, 255}, {40, 50, 60, 255}};

    const auto encoded = encode_bmp(source, 24);
    if (!encoded || encoded.bytes.size() != 62U) return false;

    auto top_down = encoded.bytes;
    top_down[22] = 0xfeU;
    top_down[23] = 0xffU;
    top_down[24] = 0xffU;
    top_down[25] = 0xffU;
    for (std::size_t i = 0; i < 4U; ++i)
        std::swap(top_down[54U + i], top_down[58U + i]);

    const auto decoded = decode_bmp(top_down);
    if (!decoded) { std::cerr << "top-down decode error=" << static_cast<int>(decoded.error) << '\n'; return false; }
    if (decoded.image.width != 1 || decoded.image.height != 2) { std::cerr << "top-down dimensions mismatch\n"; return false; }
    if (decoded.image.pixels != source.pixels)
        print_pixels("top-down pixels mismatch", source.pixels, decoded.image.pixels);
    return decoded.image.pixels == source.pixels;
}

bool rejects_invalid_header_and_pixel_offset() {
    const std::uint8_t invalid[] = {0, 1, 2, 3};
    if (decode_bmp(invalid).error != ImageIoError::InvalidHeader) return false;

    ImageData source{};
    source.width = 1;
    source.height = 1;
    source.pixels = {{1, 2, 3, 255}};
    auto encoded = encode_bmp(source, 24);
    if (!encoded) return false;
    encoded.bytes[10] = 1U;
    return decode_bmp(encoded.bytes).error == ImageIoError::InvalidHeader;
}

bool dispatches_bmp_by_signature() {
    ImageData source{};
    source.width = 1;
    source.height = 1;
    source.pixels = {{7, 8, 9, 255}};
    const auto encoded = encode_bmp(source, 24);
    if (!encoded) return false;
    const auto decoded = decode_image(encoded.bytes, ImageFormat::Auto);
    if (!decoded) { std::cerr << "auto BMP decode error=" << static_cast<int>(decoded.error) << '\n'; return false; }
    if (decoded.image.pixels != source.pixels)
        print_pixels("auto BMP pixels mismatch", source.pixels, decoded.image.pixels);
    return decoded.image.pixels == source.pixels;
}
}

int main() {
    bool passed = true;
    const auto run = [&passed](const char* name, bool (*test)()) {
        if (!test()) {
            std::cerr << "FAILED: " << name << '\n';
            passed = false;
        }
    };
    run("bmp_round_trip_24_and_32_bit", bmp_round_trip_24_and_32_bit);
    run("handles_row_padding_and_top_down_images", handles_row_padding_and_top_down_images);
    run("rejects_invalid_header_and_pixel_offset", rejects_invalid_header_and_pixel_offset);
    run("dispatches_bmp_by_signature", dispatches_bmp_by_signature);
    return passed ? 0 : 1;
}
