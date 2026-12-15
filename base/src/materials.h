#pragma once
#include "dream/render/display_list.h"

namespace floigan {
// Original US disc hashes. Only the two brothers have a unique, stable
// material group throughout a scene. Group Moigle's alternate outfits too.
inline dream::render::Material material(std::uint64_t hash) {
    using dream::render::Material;
    switch (hash) {
    case 0x4555d90a2dd1dd81ULL:
    case 0x1a6c97b9f8b99601ULL:
    case 0xa74d1dfcaf602f9dULL:
    case 0x8c2fd19ae3d8da05ULL:
    case 0x5fca19473c085789ULL:
        return Material::Foliage;
    case 0x3f1f532f73e8e015ULL:
    case 0x077a9ef51341fe9fULL:
    case 0x505c335c0dba3031ULL:
    case 0xea312c62be638902ULL:
    case 0x2d304096fd061c81ULL:
    case 0xe7a2c4521c53fe9cULL:
        return Material::Water;
    case 0xb9e10af1f91d4890ULL:
    case 0x7241655508dc459eULL:
    case 0x2f3792a351395d25ULL:
    case 0x2391bffa6f413f02ULL:
    case 0xe536f5ae15635d25ULL:
    case 0xc1196c9f970c6706ULL:
    case 0x8b83a3be3d8bb3a3ULL:
        return Material::Terrain;
    case 0xfd52de0e3c849ec1ULL:
    case 0xf8a2a847027f1a89ULL:
    case 0xd66b8970670ea704ULL:
    case 0xacb38cc2827da05bULL:
    case 0x444886be5129faa3ULL:
    case 0x7299ba53c9653912ULL:
        return Material::Actor1;
    case 0x300a5ba1e11087d7ULL:
    case 0x87bf573c67434071ULL:
    case 0x6a00586192174ae9ULL:
    case 0x1f2005751075be90ULL:
    case 0xb304153c9231220cULL:
    case 0x99c582dc4b247ec2ULL:
    case 0xba3c4260ed0faf4fULL:
    case 0x66fa4c51ad24361dULL:
    case 0x7495437cdd0d4436ULL:
    case 0xbb162aaff07101c2ULL:
    case 0x20ab85d47619f2b4ULL:
    case 0x888da47d4487e143ULL:
    case 0x56461ff6e9a18413ULL:
    case 0xe535f127be719823ULL:
    case 0x638111795be3e112ULL:
    case 0x9808b2e7242f93b8ULL:
    case 0x41adc3998ad3658bULL:
    case 0xf994515a02e7578dULL:
    case 0x2b085cefff436cc6ULL:
    case 0xc353755885bc59deULL:
    case 0x91a5c8176486572cULL:
    case 0x9e6cf5af621f5e33ULL:
    case 0xcb71c4dec786f966ULL:
    case 0xb98d10a6b2e0b75eULL:
    case 0xd1f78b5f004f329eULL:
    case 0x7efe68233563a61eULL:
    case 0x0c0bd01a594a98c6ULL:
    case 0x06714f8802c73acdULL:
    case 0x6ccacab34d9b14e8ULL:
    case 0x63a924fae93a893fULL:
    case 0x234fc5f766e5644bULL:
    case 0xe473e9ffe2da2daaULL:
    case 0xb86b70c74a92f361ULL:
    case 0x3f2318210cc7761dULL:
    case 0x509834fc13fe1e7eULL:
    case 0x35867ab16b8f4541ULL:
        return Material::Actor2;
    default:
        return Material::Scene;
    }
}
} // namespace floigan
