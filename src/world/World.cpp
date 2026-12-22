#include "World.h"
#include "../core/Log.h"
#include <cmath>
#include <algorithm>

namespace c18 {

void World::Configure(int seed_, float chunkSize_, float blockSize_, float roadWidth_) {
    seed = seed_; chunkSize = chunkSize_; blockSize = blockSize_; roadWidth = roadWidth_;
}

void World::BuildChunk(Chunk& c) {
    c.buildings.clear();
    const int per = (int)(chunkSize / blockSize); // 4x4 квартала в чанке
    for (int bz = 0; bz < per; ++bz) {
        for (int bx = 0; bx < per; ++bx) {
            uint32_t bxw = (uint32_t)(c.cx * per + bx);
            uint32_t bzw = (uint32_t)(c.cy * per + bz);
            float r0 = Hash01((uint32_t)seed, bxw * 7919u + 1u, bzw * 104729u + 2u);
            if (r0 > 0.82f) continue; // пустырь/парк

            float inner = blockSize - roadWidth;             // свободная зона квартала
            float sx = 8.f + 12.f * Hash01((uint32_t)seed + 11, bxw, bzw);
            float sz = 8.f + 12.f * Hash01((uint32_t)seed + 12, bxw, bzw);
            float marginX = 2.f + (inner - sx - 4.f) * Hash01((uint32_t)seed + 13, bxw, bzw);
            float marginZ = 2.f + (inner - sz - 4.f) * Hash01((uint32_t)seed + 14, bxw, bzw);

            Building b;
            b.hx = sx * 0.5f;
            b.hz = sz * 0.5f;
            b.x = (float)(c.cx * chunkSize + bx * blockSize + roadWidth * 0.5f + marginX + b.hx);
            b.z = (float)(c.cy * chunkSize + bz * blockSize + roadWidth * 0.5f + marginZ + b.hz);
            float hh = Hash01((uint32_t)seed + 15, bxw, bzw);
            b.height = (hh < 0.55f) ? (6.f + 14.f * hh) : (16.f + 34.f * hh);
            float cr = Hash01((uint32_t)seed + 16, bxw, bzw);
            b.r = 0.42f + 0.18f * cr;
            b.g = 0.44f + 0.16f * (1.f - cr);
            b.b = 0.50f + 0.20f * cr;
            c.buildings.push_back(b);
        }
    }
}

void World::Update(double px, double pz, int radius) {
    loadRadius = std::max(1, radius);
    int cx0 = FloorChunk(px), cz0 = FloorChunk(pz);
    for (int dz = -loadRadius; dz <= loadRadius; ++dz)
        for (int dx = -loadRadius; dx <= loadRadius; ++dx) {
            long long k = Key(cx0 + dx, cz0 + dz);
            if (chunks_.find(k) == chunks_.end()) {
                Chunk c; c.cx = cx0 + dx; c.cy = cz0 + dz;
                BuildChunk(c);
                chunks_.emplace(k, std::move(c));
            }
        }
    // выгрузка дальних чанков
    for (auto it = chunks_.begin(); it != chunks_.end();) {
        int ddx = it->second.cx - cx0, ddz = it->second.cy - cz0;
        if (std::abs(ddx) > loadRadius + 1 || std::abs(ddz) > loadRadius + 1) it = chunks_.erase(it);
        else ++it;
    }
}

void World::CollectInstances(double px, double pz, float viewDist, std::vector<Instance>& out) const {
    for (const auto& kv : chunks_) {
        for (const Building& b : kv.second.buildings) {
            float dx = (float)(b.x - px), dz = (float)(b.z - pz);
            if (std::fabs(dx) - b.hx > viewDist || std::fabs(dz) - b.hz > viewDist) continue;
            Instance in;
            in.x = dx; in.y = b.height * 0.5f; in.z = dz;
            in.hx = b.hx; in.hy = b.height * 0.5f; in.hz = b.hz;
            in.yaw = 0;
            in.r = b.r; in.g = b.g; in.b = b.b;
            out.push_back(in);
        }
    }
}

bool World::Collides(double x, double z, float radius) const {
    int cx = FloorChunk(x), cz = FloorChunk(z);
    for (int dz = -1; dz <= 1; ++dz)
        for (int dx = -1; dx <= 1; ++dx) {
            auto it = chunks_.find(Key(cx + dx, cz + dz));
            if (it == chunks_.end()) continue;
            for (const Building& b : it->second.buildings) {
                if (x + radius > b.x - b.hx && x - radius < b.x + b.hx &&
                    z + radius > b.z - b.hz && z - radius < b.z + b.hz) return true;
            }
        }
    return false;
}

void World::Resolve(double& x, double& z, float radius) const {
    for (int iter = 0; iter < 3; ++iter) {
        if (!Collides(x, z, radius)) return;
        int cx = FloorChunk(x), cz = FloorChunk(z);
        for (int dz = -1; dz <= 1; ++dz)
            for (int dx = -1; dx <= 1; ++dx) {
                auto it = chunks_.find(Key(cx + dx, cz + dz));
                if (it == chunks_.end()) continue;
                for (const Building& b : it->second.buildings) {
                    float nx = Clampf((float)x, b.x - b.hx, b.x + b.hx);
                    float nz = Clampf((float)z, b.z - b.hz, b.z + b.hz);
                    float ddx = (float)x - nx, ddz = (float)z - nz;
                    float d2 = ddx * ddx + ddz * ddz;
                    if (d2 >= radius * radius) continue;
                    if (d2 < 1e-6f) {
                        // центр внутри коробки — выталкиваем по ближайшей грани
                        float l = (float)x - (b.x - b.hx), r = (b.x + b.hx) - (float)x;
                        float t = (float)z - (b.z - b.hz), bb = (b.z + b.hz) - (float)z;
                        float m = std::min(std::min(l, r), std::min(t, bb));
                        if (m == l) x = b.x - b.hx - radius;
                        else if (m == r) x = b.x + b.hx + radius;
                        else if (m == t) z = b.z - b.hz - radius;
                        else z = b.z + b.hz + radius;
                    } else {
                        float d = std::sqrt(d2);
                        float push = radius - d;
                        x += ddx / d * push;
                        z += ddz / d * push;
                    }
                }
            }
    }
}

} // namespace c18
