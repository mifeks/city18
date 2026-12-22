#pragma once
#include "../core/Math.h"
#include "../core/Json.h"
#include "../world/World.h"
#include "../render/Renderer.h"
#include <string>
#include <vector>

namespace c18 {

struct Input {
    bool fwd = false, back = false, left = false, right = false;
    bool run = false, crouch = false, handbrake = false;
    bool interact = false;     // нажата в этом кадре (E)
    bool enterCar = false;     // нажата в этом кадре (F)
    bool save = false, load = false, toggleQuality = false;
    bool quit = false;
};

struct CarState { double x = 10, z = 40; float yaw = 0; float speed = 0; };
struct CopState { double x = 0, z = 0; float yaw = 0; };

class Game {
public:
    bool Init(World* world, Renderer* renderer, const std::string& dataDir);
    void Update(double dt, const Input& in);
    void BuildRender(std::vector<Instance>& out, float viewDist) const;
    void CameraFor(Camera& cam, Env& env) const;
    std::string Hud(double fps, int drawCalls, int instances) const;

    bool Save() const;
    bool Load();

    int Quality() const { return quality_; }
    float ViewDistance() const;
    int LoadRadius() const { return quality_ == 0 ? 1 : 2; }
    bool ShadowsEnabled() const { return quality_ > 0; }
    double PlayerX() const { return px_; }
    double PlayerZ() const { return pz_; }

private:
    World* world_ = nullptr;
    Renderer* renderer_ = nullptr;

    // настройки из config.json
    float walkSpeed_ = 3.2f, runSpeed_ = 6.4f, crouchSpeed_ = 1.6f, playerRadius_ = 0.4f;
    double startX_ = 0, startZ_ = 40, startMoney_ = 250;
    double startCarDx_ = 6;
    float carMaxSpeed_ = 22.f, carRevSpeed_ = 7.f, carAccel_ = 9.f, carBrake_ = 18.f, carDrag_ = 0.6f, carSteer_ = 1.9f, carHandbrake_ = 2.2f;
    float carHalfX_ = 1.0f, carHalfZ_ = 2.1f;
    float carR_ = 0.55f, carG_ = 0.42f, carB_ = 0.28f;
    float shopInteract_ = 4.f;
    int policeMax_ = 4;
    float policeSpeed_ = 12.5f, policeSpawnDist_ = 120.f, policeSearchRadius_ = 90.f, loseWantedTime_ = 15.f, bustRadius_ = 2.2f;
    int bustFine_ = 150;
    float viewDist_[3] = { 140.f, 220.f, 320.f };
    float fogStart_ = 60.f, fogEnd_ = 220.f;

    // состояние
    double px_ = 0, pz_ = 0;
    float pyaw_ = 0;
    bool inCar_ = false;
    CarState car_;
    std::vector<CopState> cops_;
    double money_ = 250;
    int wanted_ = 0;
    double escapeTimer_ = 0;
    double copSpawnTimer_ = 0;
    int robberyShop_ = -1;
    double robTimer_ = 0;
    bool alarmFired_ = false;
    bool lootTaken_ = false;
    int contractIdx_ = 0;
    bool contractDone_ = false;
    int quality_ = 1;
    double clockHours_ = 18.0;
    double timeNow_ = 0;
    mutable std::string prompt_;

    void UpdateOnFoot(float dt, const Input& in);
    void UpdateCar(float dt, const Input& in);
    void UpdateRobbery(float dt);
    void UpdatePolice(float dt);
    void SpawnCop();
    void Bust();
    void CompleteContract();
    int CurrentContract() const { return contractIdx_; }
    void LoadData(const std::string& dataDir);
};

} // namespace c18
