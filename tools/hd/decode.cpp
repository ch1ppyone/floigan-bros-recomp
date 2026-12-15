// Decode and name textures with the very same code used by the port.
#include "dream/render/texture_pack.h"
#include "dream/render/png.h"
#include "dream/render/texture.h"
#include <iostream>
#include <filesystem>
#include <set>
using namespace dream::render;
int main(int argc, char** argv) {
    if (argc != 2) return 1;
    unsigned width, height, format, mode, size;
    std::set<std::string> seen;
    while (std::cin >> width >> height >> format >> mode >> size) {
        if (std::cin.get() != '\n' || size > 8388608 || width > 1024 || height > 1024) return 2;
        TextureInfo t;
        t.width = width;
        t.height = height;
        t.vq = mode == 3 || mode == 4;
        t.mipmapped = mode == 2 || mode == 4;
        t.format = static_cast<PixelFormat>(format);
        std::vector<std::uint8_t> bytes(size);
        if (!std::cin.read(reinterpret_cast<char*>(bytes.data()), size)) return 3;
        std::uint64_t hash;
        if (!texture_hash(t, bytes.data(), bytes.size(), nullptr, hash)) return 4;
        const auto name = texture_file_name(t,hash);
        if (seen.insert(name).second) {
            std::vector<std::uint32_t> rgba;
            if (!decode_texture(t, bytes.data(), bytes.size(), nullptr, rgba)) return 5;
            if (!png::write_file(std::filesystem::path(argv[1])/name, rgba.data(),width,height)) return 6;
        }
        std::cout << name << '\n';
    }
}
