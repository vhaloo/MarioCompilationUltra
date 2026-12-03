#pragma once
#include "core.h"
#include "complete_map.h"
#include <unordered_map>
namespace mcu {
struct Marker {
    int x = 0, y = 0, type = 0;
    bool preview = false;
};
struct Scene {
    bool valid = false, fullMap = false, vertical = false;
    int cameraX = 0, cameraY = 0, playerX = 0, playerY = 0, width = 512, height = 432, stage = 0,
        kind = 0;
    std::string id;
    std::vector<Marker> markers;
};
struct Canvas {
    int width = 0, height = 0;
    float x = 0, y = 0, worldWidth = 0, worldHeight = 0;
    std::vector<uint32_t> pixels;
};
class World {
    struct CachedTile {
        std::array<uint32_t, 64> pixels{};
        uint64_t changedAt = 0;
    };
    std::unordered_map<uint64_t, CachedTile> cache;
    std::vector<std::array<uint32_t, 256>> blockPixels;
    std::vector<std::array<uint32_t, 256>> secondaryPixels;
    std::vector<std::array<uint16_t, 4>> blockAttributes;
    std::vector<uint32_t> scenery;
    std::vector<uint8_t> actorMask;
    std::vector<uint32_t> backdropPixels;
    uint64_t backdropFrame = ~uint64_t(0);
    mutable std::array<std::unordered_map<uint16_t, std::array<uint32_t, 64>>, 4> decodedTiles;
    mutable std::vector<int> completeIndex;
    mutable std::vector<std::array<uint32_t, 256>> completeBlocks;
    int sceneryW = 0, sceneryH = 0;
    uint64_t graphicsVersion = ~uint64_t(0);
    bool terrainPrepared = false;
    uint64_t graphicsRevision = 0, observedRevision = 0;
    uint64_t sceneryRevision = 0, retainedScenery = 0;
    std::vector<uint32_t> retainedPixels;
    std::array<double, 28> retainedKey{};
    uint64_t retainedGraphics = 0, retainedObserved = 0, retainedMap = 0;
    bool retainedValid = false;
    std::vector<uint8_t> graphicsVram;
    std::array<bool, 544> blockValid{};
    std::array<uint16_t, 256> graphicsPalette{};
    std::array<int, 10> graphicsKey{};
    bool graphicsCached = false;
    int lastStage = -1, lastKind = -1, minX = 0, maxX = 256, minY = 0, maxY = 224,
        previousCameraX = 0, previousCameraY = 0;
    uint64_t lastFrame = ~uint64_t(0);
    uint64_t seenRestore = 0;
    bool wholeLevel = false, needScenery = false, cameraReady = false, lastFullMap = false;
    uint32_t tilePixel(const McuVideo &, int bg, uint16_t attr, int x, int y) const;
    const std::array<uint32_t, 64> &preparedTile(const McuVideo &, int bg, uint16_t attr) const;
    void copyQuadrant(const McuVideo &, int bg, uint16_t attr, uint32_t *destination) const;
    uint32_t preparedTilePixel(const McuVideo &, int bg, uint16_t attr, int x, int y) const;
    void copyBgRow(const McuVideo &, int bg, int x, int y, uint32_t *dst, int length) const;
    uint32_t bgPixel(const McuVideo &, int bg, int x, int y, bool prepared = false,
                     bool *high = nullptr) const;
    uint32_t terrain(const Core &, const Scene &, int x, int y) const;
    const std::array<uint32_t, 256> *completeBlock(const Core &, int id) const;
    uint32_t backdrop(const Core &, const Scene &, int x, int y) const;
    void remember(const Core &, const Scene &);
    void prepareGraphics(const Core &, const Scene &, bool terrain = true);

  public:
    Canvas canvas;
    Scene scene;
    CompleteMap complete;
    const std::vector<uint32_t> &ambientPixels(const Core &);
    bool expanded = false, retainTerrain = true, canvasRasterized = false, cleanOverview = false;
    uint64_t terrainBuilds = 0, terrainReuses = 0;
    size_t knownTiles() const { return cache.size(); }
    void reset() {
        lastStage = -1;
        lastKind = -1;
        lastFrame = ~uint64_t(0);
        cameraReady = false;
        backdropFrame = ~uint64_t(0);
        cache.clear();
        graphicsVersion = ~uint64_t(0);
        graphicsCached = false;
        retainedValid = false;
        retainedPixels.clear();
        complete.reset();
    }
    Scene inspect(const Core &, bool completeView = false) const;
    void compose(const Core &, Settings &, int drawableWidth, int drawableHeight,
                 float resolutionScale = 1.f, bool raster = true);
    void rasterCanvas(const Core &, const Settings &);
    uint32_t volumeLayer(const Core &, int bg, int x, int y, bool &high) const;
    uint32_t volumeTerrain(const Core &, int layer, int x, int y, bool &high) const;
    uint32_t decodeTileForTest(const McuVideo &s, int bg, uint16_t a, int x, int y) const {
        return tilePixel(s, bg, a, x, y);
    }
    uint32_t sampleTerrainForTest(const Core &c, int x, int y) const {
        return terrain(c, scene, x, y);
    }
    uint32_t sampleLayerForTest(const McuVideo &s, int bg, int x, int y) const {
        return bgPixel(s, bg, x, y);
    }
};
} // namespace mcu
