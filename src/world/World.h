#pragma once
#include "../core/Math.h"
#include "../render/Renderer.h"
#include <vector>
#include <string>
#include <unordered_map>

namespace c18 {

struct Building { float x = 0, z = 0; float hx = 0, hz = 0; float height = 0; float r = 0.5f, g = 0.5f, b = 0.55f; };
struct Chunk { int cx = 0, cy = 0; std::vector<Building> buildings; };
struct ShopDef { int id = 0; std::string name, type; double x = 0, z = 0; float radius = 5.f; int loot = 300; float lootTime = 15.f, alarmAt = 3.f; };
struct ContractDef { int id = 0, chapter = 1; std::string title, description; int shopId = 0, reward = 500, bonusNoKills = 100; };

class World {
public:
    int seed = 180018;
    float chunkSize = 256.f;
    float blockSize = 64.f;
    float roadWidth = 12.f;
    int loadRadius = 2;
    std::vector<ShopDef> shops;
    std::vector<ContractDef> contracts;

    void Configure(int seed_, float chunkSize_, float blockSize_, float roadWidth_);
    void Update(double px, double pz, int radius);
    void CollectInstances(double px, double pz, float viewDist, std::vector<Instance>& out) const;
    bool Collides(double x, double z, float radius) const;
    void Resolve(double& x, double& z, float radius) const;
    int LoadedChunks() const { return (int)chunks_.size(); }

private:
    std::unordered_map<long long, Chunk> chunks_;
    static long long Key(int cx, int cy) { return (long long)(uint32_t)cx << 32 | (uint32_t)cy; }
    int FloorChunk(double v) const { return (int)std::floor(v / chunkSize); }
    void BuildChunk(Chunk& c);
};

} // namespace c18
