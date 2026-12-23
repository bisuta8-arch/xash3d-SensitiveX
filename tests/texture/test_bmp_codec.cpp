#include "texture/bmp_codec.hpp"

using namespace sx::texture;

namespace {
bool bmp_round_trip_24_and_32_bit() {
    ImageData source{};
    source.width = 2;
    source.height = 2;
    source.pixels = {
        {255, 0, 0, 255}, {0, 255, 0, 128},
        {0, 0, 255, 64}, {255, 255, 255, 0}
    };

    const auto encoded24 = encode_bmp(source, 24);
    if (!encoded24 || encoded24.bytes.size() != 70U) return false;
    const auto decoded24 = decode_bmp(encoded24.bytes);
    if (!decoded24 || decoded24.image.width != 2 || decoded24.image.height != 2)
        return false;
    if (decoded24.image.pixels[0] != Rgba8{255, 0, 0, 255}) return false;
    if (decoded24.image.pixels[1] != Rgba8{0, 255, 0, 255}) return false;

    const auto encoded32 = encode_bmp(source, 32);
    if (!encoded32) return false;
    const auto decoded32 = decode_bmp(encoded32.bytes);
    return decoded32 && decoded32.image.pixels == source.pixels;
}

bool rejects_invalid_header() {
    const std::uint8_t invalid[] = {0, 1, 2, 3};
    return decode_bmp(invalid).error == ImageIoError::InvalidHeader;
}
}

int main() {
    return bmp_round_trip_24_and_32_bit() && rejects_invalid_header() ? 0 : 1;
}
