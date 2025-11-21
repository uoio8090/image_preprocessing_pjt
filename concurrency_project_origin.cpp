#include <algorithm>
#include <chrono>
#include <cstdint>
#include <execution>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>
#include <deque>
#include <thread>
#include <mutex>
#include <condition_variable>

#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"

namespace fs = std::filesystem;
using Clock = std::chrono::steady_clock;

struct Pixel {
    std::uint8_t r, g, b;
};

struct Image {
    int width{};
    int height{};
    std::vector<Pixel> data;
};

bool loadImage(const fs::path& path, Image& img) {
    int w, h, channels;
    unsigned char* data = stbi_load(path.string().c_str(), &w, &h, &channels, 3);
    if (!data) {
        std::cerr << "[LOAD FAIL] " << path << "\n";
        return false;
    }

    img.width = w;
    img.height = h;
    img.data.resize(static_cast<std::size_t>(w) * h);

    for (int i = 0; i < w * h; ++i) {
        img.data[i].r = data[i * 3 + 0];
        img.data[i].g = data[i * 3 + 1];
        img.data[i].b = data[i * 3 + 2];
    }

    stbi_image_free(data);
    return true;
}

bool saveImage(const fs::path& path, const Image& img) {
    std::vector<unsigned char> buffer(static_cast<std::size_t>(img.width) * img.height * 3);
    for (int i = 0; i < img.width * img.height; ++i) {
        buffer[i * 3 + 0] = img.data[i].r;
        buffer[i * 3 + 1] = img.data[i].g;
        buffer[i * 3 + 2] = img.data[i].b;
    }

    int ok = stbi_write_png(
        path.string().c_str(),
        img.width, img.height,
        3,
        buffer.data(),
        img.width * 3
    );
    if (!ok) {
        std::cerr << "[SAVE FAIL] " << path << "\n";
        return false;
    }
    return true;
}

void toGrayscale(Image& img) {
    auto grayFunc = [](Pixel p) -> Pixel {
        int y = (static_cast<int>(p.r) + p.g + p.b) / 3;
        if (y < 0) y = 0;
        if (y > 255) y = 255;
        std::uint8_t g = static_cast<std::uint8_t>(y);
        return Pixel{ g, g, g };
        };

    std::transform(
        img.data.begin(), img.data.end(),
        img.data.begin(),
        grayFunc);
}

int main() {
    fs::path inputDir = "input";
    fs::path outputDir = "output";

    if (!fs::exists(inputDir) || !fs::is_directory(inputDir)) {
        std::cerr << "Input directory '" << inputDir.string()
            << "' not found. input 폴더 만들고 이미지 넣어주세요.\n";
        return 1;
    }
    fs::create_directories(outputDir);

    std::vector<fs::path> files;
    for (const auto& entry : fs::directory_iterator(inputDir)) {
        if (!entry.is_regular_file()) continue;
        auto ext = entry.path().extension().string();
        for (auto& c : ext) c = static_cast<char>(std::tolower(c));
        if (ext == ".jpg" || ext == ".jpeg" || ext == ".png") {
            files.push_back(entry.path());
        }
    }

    if (files.empty()) {
        std::cerr << "No .jpg/.jpeg/.png files found in '"
            << inputDir.string() << "'.\n";
        return 1;
    }

    std::cout << "Images: " << files.size() << "\n\n";

    auto start = Clock::now();

    int processed = 0;
    long long totalPixels = 0;

    for (const auto& p : files) {
        Image img;
        if (!loadImage(p, img)) continue;

        toGrayscale(img);

        fs::path outPath = outputDir /
            ("gray_" + p.filename().string());

        if (!saveImage(outPath, img)) continue;

        processed++;
        totalPixels += static_cast<long long>(img.width) * img.height;

        std::cout << "[SINGLE] " << p.filename().string()
            << " -> " << outPath.filename().string()
            << " done\n";
    }

    auto end = Clock::now();
    auto elapsedMs =
        std::chrono::duration_cast<std::chrono::milliseconds>(end - start).count();

    std::cout << "\n=== RESULT ===\n";
    std::cout << "Elapsed(ms)    : " << elapsedMs << "\n";
    std::cout << "Processed      : " << processed << " / " << files.size() << "\n";
    std::cout << "Total pixels   : " << totalPixels << "\n";
    std::cout << "Throughput(img): "
        << (elapsedMs > 0 ? processed * 1000.0 / elapsedMs : 0.0)
        << " img/sec\n";
    std::cout << "====================\n";

    return 0;
}
