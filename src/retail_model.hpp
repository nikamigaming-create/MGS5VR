#pragma once
#include <dxgiformat.h>
#include <array>
#include <cstdint>
#include <filesystem>
#include <limits>
#include <optional>
#include <string>
#include <vector>

namespace mgs5vr::retail {
// Vertex payload decoded directly from the retail Fox Engine FMDL.  The
// positions and triangle indices are not authored or simplified. FMDL
// Studio applies the same X reflection when importing FOX assets.
struct Vertex {
    float position[3]{};
    float normal[3]{};
    float uv[2]{};
    float tangent[4]{};
};

struct RetailModel {
    std::vector<Vertex> vertices;
    std::vector<uint16_t> indices;
    std::filesystem::path path;
    bool authoredTangents{true};
    std::string sha256;
    bool nativeBinocularMaterial{};
    std::array<float,4> nativeMaterialIndices{};
    float min[3]{std::numeric_limits<float>::max(),std::numeric_limits<float>::max(),std::numeric_limits<float>::max()};
    float max[3]{std::numeric_limits<float>::lowest(),std::numeric_limits<float>::lowest(),std::numeric_limits<float>::lowest()};
};

struct RetailTexture {
    std::filesystem::path path;
    std::string sha256;
    DXGI_FORMAT format{DXGI_FORMAT_UNKNOWN};
    uint32_t width{},height{};
    std::vector<std::vector<uint8_t>> mipData;
};

std::string ownedAssetDigest(const std::vector<uint8_t>& bytes);
std::optional<RetailModel> readRetailFmdl(const std::filesystem::path& path, std::string& failure, int selectedMesh = -1,
                                          bool nativeAxes = false);
std::optional<RetailTexture> readRetailDds(const std::filesystem::path& path, std::string& failure);
}
