#include "Game.h"
#include "../core/Log.h"
#include <cstdio>
#include <cmath>
#include <algorithm>
#include <cstring>

namespace c18 {

static const float kPi = 3.14159265f;

bool Game::Init(World* world, Renderer* renderer, const std::string& dataDir) {
    world_ = world;
    renderer_ = renderer;
    LoadData(dataDir);

    world_->Configure(world_->seed, world_->chunkSize, world_->blockSize, world_->roadWidth);

    px_ = startX_; pz_ = startZ_; pyaw_ = 0; inCar_ = false;
    car_.x = startX_ + startCarDx_; car_.z = startZ_; car_.yaw = 0; car_.speed = 0;
    cops_.clear();
    money_ = startMoney_;
    wanted_ = 0; escapeTimer_ = 0; copSpawnTimer_ = 0;
    robberyShop_ = -1; robTimer_ = 0; alarmFired_ = false; lootTaken_ = false;
    contractIdx_ = 0; contractDone_ = false;
    timeNow_ = 0;
    clockHours_ = 18.0;

    LogMsg("Game: старт (деньги %.0f, контрактов %d, магазинов %d, качество %d)",
        money_, (int)world_->contracts.size(), (int)world_->shops.size(), quality_);
    return true;
}

void Game::LoadData(const std::string& dataDir) {
    std::string err;
    // --- config.json ---
    Json cfg = Json::LoadFile(dataDir + "/config.json", &err);
    if (!cfg.IsObject()) { LogMsg("config.json: %s — беру значения по умолчанию", err.c_str()); }
    else {
        world_->seed = cfg.Int("seed", 180018);
        const Json* w = cfg.Get("world");
        if (w) {
            world_->chunkSize = (float)w->Num("chunkSize", 256.0);
            world_->blockSize = (float)w->Num("blockSize", 64.0);
            world_->roadWidth = (float)w->Num("roadWidth", 12.0);
        }
        const Json* pl = cfg.Get("player");
        if (pl) {
            walkSpeed_ = (float)pl->Num("walkSpeed", 3.2);
            runSpeed_ = (float)pl->Num("runSpeed", 6.4);
            crouchSpeed_ = (float)pl->Num("crouchSpeed", 1.6);
            playerRadius_ = (float)pl->Num("radius", 0.4);
            money_ = startMoney_ = pl->Num("startMoney", 250);
            const Json* sp = pl->Get("startPos");
            if (sp && sp->IsArray() && sp->arr.size() >= 3) { startX_ = sp->arr[0].num; startZ_ = sp->arr[2].num; }
            const Json* off = pl->Get("startCarOffset");
            if (off && off->IsArray() && off->arr.size() >= 3) startCarDx_ = off->arr[0].num;
        }
        const Json* vh = cfg.Get("vehicle");
        if (vh) {
            carMaxSpeed_ = (float)vh->Num("maxSpeed", 22.0);
            carRevSpeed_ = (float)vh->Num("reverseSpeed", 7.0);
            carAccel_ = (float)vh->Num("accel", 9.0);
            carBrake_ = (float)vh->Num("brake", 18.0);
            carDrag_ = (float)vh->Num("drag", 0.6);
            carSteer_ = (float)vh->Num("steer", 1.9);
            carHandbrake_ = (float)vh->Num("handbrake", 2.2);
            const Json* he = vh->Get("halfExtents");
            if (he && he->IsArray() && he->arr.size() >= 3) { carHalfX_ = (float)he->arr[0].num; carHalfZ_ = (float)he->arr[2].num; }
            const Json* col = vh->Get("color");
            if (col && col->IsArray() && col->arr.size() >= 3) { carR_ = (float)col->arr[0].num; carG_ = (float)col->arr[1].num; carB_ = (float)col->arr[2].num; }
        }
        const Json* rb = cfg.Get("robbery");
        if (rb) shopInteract_ = (float)rb->Num("interactRadius", 4.0);
        const Json* po = cfg.Get("police");
        if (po) {
            policeMax_ = po->Int("maxUnits", 4);
            policeSpeed_ = (float)po->Num("speed", 12.5);
            policeSpawnDist_ = (float)po->Num("spawnDistance", 120.0);
            policeSearchRadius_ = (float)po->Num("searchRadius", 90.0);
            loseWantedTime_ = (float)po->Num("loseWantedTime", 15.0);
            bustRadius_ = (float)po->Num("bustRadius", 2.2);
            bustFine_ = po->Int("bustFine", 150);
        }
        const Json* gr = cfg.Get("graphics");
        if (gr) {
            viewDist_[0] = (float)gr->Num("viewDistanceLow", 140.0);
            viewDist_[1] = (float)gr->Num("viewDistanceMedium", 220.0);
            viewDist_[2] = (float)gr->Num("viewDistanceHigh", 320.0);
            fogStart_ = (float)gr->Num("fogStart", 60.0);
            fogEnd_ = (float)gr->Num("fogEnd", 220.0);
        }
    }

    // --- shops.json ---
    world_->shops.clear();
    Json shops = Json::LoadFile(dataDir + "/shops.json", &err);
    if (shops.IsArray()) {
        for (const Json& it : shops.arr) {
            if (!it.IsObject()) continue;
            ShopDef s;
            s.id = it.Int("id", (int)world_->shops.size());
            s.name = it.Str("name", "Магазин");
            s.type = it.Str("type", "shop");
            s.x = it.Num("x", 0); s.z = it.Num("z", 0);
            s.radius = (float)it.Num("radius", 5.0);
            s.loot = it.Int("loot", 300);
            s.lootTime = (float)it.Num("lootTime", 15.0);
            s.alarmAt = (float)it.Num("alarmAt", 3.0);
            world_->shops.push_back(s);
        }
    } else LogMsg("shops.json: %s — магазинов нет", err.c_str());

    // --- contracts.json ---
    world_->contracts.clear();
    Json cons = Json::LoadFile(dataDir + "/contracts.json", &err);
    if (cons.IsArray()) {
        for (const Json& it : cons.arr) {
            if (!it.IsObject()) continue;
            ContractDef c;
            c.id = it.Int("id", (int)world_->contracts.size());
            c.chapter = it.Int("chapter", 1);
            c.title = it.Str("title", "Контракт");
            c.description = it.Str("description", "");
            c.shopId = it.Int("shopId", 0);
            c.reward = it.Int("reward", 500);
            c.bonusNoKills = it.Int("bonusNoKills", 100);
            world_->contracts.push_back(c);
        }
    } else LogMsg("contracts.json: %s — контрактов нет", err.c_str());
}

float Game::ViewDistance() const {
    int q = quality_ < 0 ? 0 : (quality_ > 2 ? 2 : quality_);
    return viewDist_[q];
}

void Game::Update(double dtIn, const Input& in) {
    float dt = (float)dtIn;
    if (dt <= 0 || dt > 0.1f) dt = 0.016f;
    timeNow_ += dt;
    clockHours_ = 18.0 + std::fmod((float)timeNow_ / 60.f, 24.f); // 1 минута = 1 час (упрощённо)
    if (clockHours_ >= 24.0) clockHours_ -= 24.0;

    if (in.toggleQuality) quality_ = (quality_ + 1) % 3;
    if (in.save) Save();
    if (in.load) Load();

    // вход/выход из машины
    if (in.enterCar) {
        if (inCar_) {
            inCar_ = false;
            px_ = car_.x + std::cos(car_.yaw) * 2.4;
            pz_ = car_.z - std::sin(car_.yaw) * 2.4;
            world_->Resolve(px_, pz_, playerRadius_);
            pyaw_ = car_.yaw;
            car_.speed = 0;
        } else if (DistXZ(Vec3((float)px_, 0, (float)pz_), Vec3((float)car_.x, 0, (float)car_.z)) < 3.8f) {
            inCar_ = true;
            px_ = car_.x; pz_ = car_.z; pyaw_ = car_.yaw;
        }
    }

    if (inCar_) UpdateCar(dt, in);
    else UpdateOnFoot(dt, in);

    // взаимодействие: начать ограбление
    if (in.interact && !inCar_ && robberyShop_ < 0) {
        for (const ShopDef& s : world_->shops) {
            if (DistXZ(Vec3((float)px_, 0, (float)pz_), Vec3((float)s.x, 0, (float)s.z)) <= s.radius + 1.0f) {
                robberyShop_ = s.id; robTimer_ = 0; alarmFired_ = false; lootTaken_ = false;
                LogMsg("Ограбление началось: %s", s.name.c_str());
                break;
            }
        }
    }

    UpdateRobbery(dt);
    UpdatePolice(dt);

    // розыск: сброс при отрыве от полиции
    if (wanted_ > 0) {
        float minDist = 1e9f;
        for (const CopState& c : cops_) {
            float d = DistXZ(Vec3((float)px_, 0, (float)pz_), Vec3((float)c.x, 0, (float)c.z));
            if (d < minDist) minDist = d;
        }
        if (cops_.empty() || minDist > policeSearchRadius_) escapeTimer_ += dt;
        else escapeTimer_ = 0;

        if (escapeTimer_ >= loseWantedTime_) {
            wanted_ = 0; cops_.clear(); escapeTimer_ = 0;
            LogMsg("Розыск сброшен");
            if (lootTaken_ && !contractDone_) CompleteContract();
        }
    }

    // подсказка
    prompt_.clear();
    if (inCar_) {
        prompt_ = "F — выйти · Space — ручник";
    } else if (robberyShop_ >= 0) {
        prompt_ = "Ограбление идёт — жди кассу";
    } else {
        Vec3 p((float)px_, 0, (float)pz_);
        if (DistXZ(p, Vec3((float)car_.x, 0, (float)car_.z)) < 3.8f) prompt_ = "F — сесть в машину";
        for (const ShopDef& s : world_->shops) {
            if (DistXZ(p, Vec3((float)s.x, 0, (float)s.z)) <= s.radius + 1.0f) {
                prompt_ = "E — ограбить: " + s.name;
                break;
            }
        }
    }
}

void Game::UpdateOnFoot(float dt, const Input& in) {
    float turn = 2.6f;
    if (in.left) pyaw_ += turn * dt;
    if (in.right) pyaw_ -= turn * dt;
    float sp = in.crouch ? crouchSpeed_ : (in.run ? runSpeed_ : walkSpeed_);
    float move = 0;
    if (in.fwd) move += 1.f;
    if (in.back) move -= 0.6f;
    double fx = std::sin(pyaw_), fz = std::cos(pyaw_);
    px_ += fx * sp * move * dt;
    pz_ += fz * sp * move * dt;
    world_->Resolve(px_, pz_, playerRadius_);
}

void Game::UpdateCar(float dt, const Input& in) {
    float throttle = in.fwd ? 1.f : (in.back ? -1.f : 0.f);
    if (throttle > 0) car_.speed += carAccel_ * dt;
    else if (throttle < 0) {
        if (car_.speed > 0.5f) car_.speed -= carBrake_ * dt;
        else car_.speed -= carAccel_ * 0.6f * dt;
    }
    if (in.handbrake) car_.speed *= std::max(0.f, 1.f - carHandbrake_ * dt);
    car_.speed -= car_.speed * carDrag_ * dt;
    car_.speed = Clampf(car_.speed, -carRevSpeed_, carMaxSpeed_);
    if (std::fabs(car_.speed) < 0.05f && throttle == 0) car_.speed = 0;

    float steer = 0;
    if (in.left) steer += 1;
    if (in.right) steer -= 1;
    float grip = Clampf(std::fabs(car_.speed) / 6.f, 0.f, 1.f);
    car_.yaw += steer * carSteer_ * grip * dt * (car_.speed >= 0 ? 1.f : -1.f);

    double fx = std::sin(car_.yaw), fz = std::cos(car_.yaw);
    double nx = car_.x + fx * car_.speed * dt;
    double nz = car_.z + fz * car_.speed * dt;
    double rx = nx, rz = nz;
    world_->Resolve(rx, rz, carHalfX_ + 0.3f);
    if (std::fabs(rx - nx) > 0.001 || std::fabs(rz - nz) > 0.001) car_.speed *= 0.25f;
    car_.x = rx; car_.z = rz;
    px_ = car_.x; pz_ = car_.z; pyaw_ = car_.yaw;
}

void Game::UpdateRobbery(float dt) {
    if (robberyShop_ < 0) return;
    const ShopDef* shop = nullptr;
    for (const ShopDef& s : world_->shops) if (s.id == robberyShop_) { shop = &s; break; }
    if (!shop) { robberyShop_ = -1; return; }

    robTimer_ += dt;
    if (!alarmFired_ && robTimer_ >= shop->alarmAt) {
        alarmFired_ = true;
        if (wanted_ < 1) wanted_ = 1;
        copSpawnTimer_ = 0;
        LogMsg("Сигнализация! Розыск %d", wanted_);
    }
    if (!lootTaken_ && robTimer_ >= shop->lootTime) {
        lootTaken_ = true;
        money_ += shop->loot;
        LogMsg("Касса опустошена: +%d (всего %.0f)", shop->loot, money_);
        robberyShop_ = -1;
    }
}

void Game::SpawnCop() {
    double ang = (double)(timeNow_ * 1.7 + cops_.size() * 2.1);
    for (int attempt = 0; attempt < 6; ++attempt) {
        double a = ang + attempt * 1.05;
        double cx = px_ + std::sin(a) * policeSpawnDist_;
        double cz = pz_ + std::cos(a) * policeSpawnDist_;
        world_->Resolve(cx, cz, 1.2);
        if (!world_->Collides(cx, cz, 1.2)) {
            CopState c;
            c.x = cx; c.z = cz;
            c.yaw = (float)std::atan2((double)px_ - cx, (double)pz_ - cz);
            cops_.push_back(c);
            return;
        }
    }
}

void Game::UpdatePolice(float dt) {
    if (wanted_ <= 0) { cops_.clear(); return; }

    copSpawnTimer_ -= dt;
    if ((int)cops_.size() < policeMax_ && copSpawnTimer_ <= 0) {
        SpawnCop();
        copSpawnTimer_ = 3.0;
    }

    for (CopState& c : cops_) {
        float dx = (float)(px_ - c.x), dz = (float)(pz_ - c.z);
        float dist = std::sqrt(dx * dx + dz * dz);
        if (dist > 0.01f) {
            float nx = dx / dist, nz = dz / dist;
            c.yaw = std::atan2(nx, nz);
            double sx = c.x + nx * policeSpeed_ * dt;
            double sz = c.z + nz * policeSpeed_ * dt;
            world_->Resolve(sx, sz, 1.1);
            c.x = sx; c.z = sz;
        }
        if (dist < bustRadius_) { Bust(); return; }
    }
}

void Game::Bust() {
    money_ = std::max(0.0, money_ - bustFine_);
    LogMsg("Задержан! Штраф %d, денег осталось %.0f", bustFine_, money_);
    wanted_ = 0; cops_.clear(); escapeTimer_ = 0;
    robberyShop_ = -1; robTimer_ = 0; alarmFired_ = false; lootTaken_ = false;
    inCar_ = false;
    px_ = startX_; pz_ = startZ_; pyaw_ = 0;
    car_.x = startX_ + startCarDx_; car_.z = startZ_; car_.yaw = 0; car_.speed = 0;
}

void Game::CompleteContract() {
    contractDone_ = false;
    if (contractIdx_ < 0 || contractIdx_ >= (int)world_->contracts.size()) return;
    const ContractDef& con = world_->contracts[(size_t)contractIdx_];
    money_ += con.reward;
    LogMsg("Контракт «%s» выполнен: +%d (всего %.0f)", con.title.c_str(), con.reward, money_);
    contractIdx_ = (contractIdx_ + 1) % (int)world_->contracts.size();
    contractDone_ = true;
    lootTaken_ = false;
    Save();
}

void Game::BuildRender(std::vector<Instance>& out, float viewDist) const {
    out.clear();
    // земля
    Instance g;
    g.x = 0; g.y = -0.55f; g.z = 0;
    g.hx = 400.f; g.hy = 0.5f; g.hz = 400.f;
    g.r = 0.20f; g.g = 0.26f; g.b = 0.22f;
    out.push_back(g);

    // здания
    world_->CollectInstances(px_, pz_, viewDist, out);

    // маркеры магазинов
    for (const ShopDef& s : world_->shops) {
        float dx = (float)(s.x - px_), dz = (float)(s.z - pz_);
        if (std::fabs(dx) > viewDist || std::fabs(dz) > viewDist) continue;
        float bob = 0.8f * std::sin((float)timeNow_ * 3.f);
        Instance m;
        m.x = dx; m.y = 6.f + bob; m.z = dz;
        m.hx = 0.6f; m.hy = 0.6f; m.hz = 0.6f;
        m.yaw = (float)timeNow_;
        m.r = 1.f; m.g = 0.82f; m.b = 0.2f;
        out.push_back(m);
    }

    // машина
    {
        float dx = (float)(car_.x - px_), dz = (float)(car_.z - pz_);
        Instance c;
        c.x = dx; c.y = 0.75f; c.z = dz;
        c.hx = carHalfX_; c.hy = 0.7f; c.hz = carHalfZ_;
        c.yaw = car_.yaw;
        c.r = carR_; c.g = carG_; c.b = carB_;
        out.push_back(c);
    }

    // игрок на ногах
    if (!inCar_) {
        Instance p;
        p.x = 0; p.y = 0.9f; p.z = 0;
        p.hx = 0.35f; p.hy = 0.9f; p.hz = 0.35f;
        p.r = 0.25f; p.g = 0.55f; p.b = 0.95f;
        out.push_back(p);
    }

    // полиция
    for (const CopState& cp : cops_) {
        float dx = (float)(cp.x - px_), dz = (float)(cp.z - pz_);
        Instance c;
        c.x = dx; c.y = 0.75f; c.z = dz;
        c.hx = 1.0f; c.hy = 0.7f; c.hz = 2.0f;
        c.yaw = cp.yaw;
        c.r = 0.92f; c.g = 0.92f; c.b = 0.98f;
        out.push_back(c);

        float blink = std::fmod((float)timeNow_ * 6.f, 2.f) < 1.f ? 1.f : 0.f;
        Instance l;
        l.x = dx; l.y = 1.75f; l.z = dz;
        l.hx = 0.25f; l.hy = 0.25f; l.hz = 0.25f;
        l.r = 1.f; l.g = blink; l.b = blink;
        out.push_back(l);
    }
}

void Game::CameraFor(Camera& cam, Env& env) const {
    float fx = std::sin(pyaw_), fz = std::cos(pyaw_);
    float dist = inCar_ ? 12.f : 7.f;
    float height = inCar_ ? 6.0f : 4.4f;
    cam.pos = Vec3(-fx * dist, height, -fz * dist);
    cam.target = Vec3(fx * 2.0f, 1.2f, fz * 2.0f);
    cam.fovDeg = 60.f;
    cam.nearZ = 0.15f;
    cam.farZ = 500.f;

    float h = (float)clockHours_;
    float day = Clampf(std::sin(h / 24.f * 6.28318f - 1.5708f) * 0.5f + 0.5f, 0.f, 1.f);
    env.sunDir = Norm(Vec3(0.45f, 0.25f + day * 0.8f, 0.35f));
    env.sunColor = Vec3(0.35f + day * 0.75f, 0.33f + day * 0.68f, 0.30f + day * 0.55f);
    env.ambient = Vec3(0.14f + day * 0.30f, 0.16f + day * 0.30f, 0.22f + day * 0.30f);
    env.fogColor = Vec3(0.10f + day * 0.55f, 0.13f + day * 0.60f, 0.20f + day * 0.55f);
    env.fogStart = fogStart_;
    env.fogEnd = fogEnd_;
    env.shadows = ShadowsEnabled();
}

std::string Game::Hud(double fps, int drawCalls, int instances) const {
    char buf[640];
    const ContractDef* con = (contractIdx_ >= 0 && contractIdx_ < (int)world_->contracts.size())
        ? &world_->contracts[(size_t)contractIdx_] : nullptr;
    std::snprintf(buf, sizeof(buf),
        "18: Свободный Город | $%.0f | розыск %d* | контракт: %s | fps %.0f | dc %d | inst %d%s%s",
        money_, wanted_,
        con ? con->title.c_str() : "свободная езда",
        fps, drawCalls, instances,
        prompt_.empty() ? "" : " | ",
        prompt_.c_str());
    return std::string(buf);
}

bool Game::Save() const {
    FILE* f = std::fopen("save.json", "w");
    if (!f) { LogMsg("Не удалось записать save.json"); return false; }
    std::fprintf(f,
        "{\n  \"money\": %.2f,\n  \"wanted\": %d,\n  \"contract\": %d,\n"
        "  \"px\": %.3f,\n  \"pz\": %.3f,\n  \"pyaw\": %.4f,\n  \"inCar\": %s,\n"
        "  \"carX\": %.3f,\n  \"carZ\": %.3f,\n  \"carYaw\": %.4f,\n"
        "  \"quality\": %d,\n  \"clock\": %.3f\n}\n",
        money_, wanted_, contractIdx_,
        px_, pz_, pyaw_, inCar_ ? "true" : "false",
        car_.x, car_.z, car_.yaw,
        quality_, clockHours_);
    std::fclose(f);
    LogMsg("Сохранено в save.json (деньги %.0f, контракт %d)", money_, contractIdx_);
    return true;
}

bool Game::Load() {
    std::string err;
    Json j = Json::LoadFile("save.json", &err);
    if (!j.IsObject()) { LogMsg("Загрузка не удалась: %s", err.c_str()); return false; }
    money_ = j.Num("money", money_);
    wanted_ = j.Int("wanted", wanted_);
    contractIdx_ = j.Int("contract", contractIdx_);
    px_ = j.Num("px", px_);
    pz_ = j.Num("pz", pz_);
    pyaw_ = (float)j.Num("pyaw", pyaw_);
    inCar_ = j.Flag("inCar", inCar_);
    car_.x = j.Num("carX", car_.x);
    car_.z = j.Num("carZ", car_.z);
    car_.yaw = (float)j.Num("carYaw", car_.yaw);
    car_.speed = 0;
    quality_ = j.Int("quality", quality_);
    clockHours_ = j.Num("clock", clockHours_);
    cops_.clear();
    escapeTimer_ = 0;
    robberyShop_ = -1;
    LogMsg("Загружено из save.json (деньги %.0f, контракт %d)", money_, contractIdx_);
    return true;
}

} // namespace c18
