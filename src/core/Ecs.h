#pragma once
#include <cstdint>
#include <vector>
#include <typeindex>
#include <unordered_map>
#include <memory>

namespace c18 {

// Минимальная ECS: сущность — uint32_t, компоненты — плотные пулы.
using Entity = uint32_t;
constexpr Entity kNullEntity = 0;

struct Transform { float x = 0, y = 0, z = 0; float yaw = 0; };
struct Velocity { float x = 0, z = 0; };
struct Body { float radius = 0.4f; float height = 1.8f; float halfX = 0, halfZ = 0, halfY = 0; };
struct Renderable { float hx = 0.5f, hy = 0.5f, hz = 0.5f; float r = 1, g = 1, b = 1; };

class PoolBase {
public:
    virtual ~PoolBase() = default;
    virtual void* Get(Entity e) = 0;
    virtual void Add(Entity e) = 0;
    virtual void Remove(Entity e) = 0;
    virtual bool Has(Entity e) const = 0;
};

template<class T>
class Pool : public PoolBase {
public:
    std::vector<Entity> dense;
    std::vector<T> data;
    std::unordered_map<Entity, size_t> sparse;

    void* Get(Entity e) override {
        auto it = sparse.find(e);
        return it == sparse.end() ? nullptr : &data[it->second];
    }
    void Add(Entity e) override {
        if (sparse.find(e) != sparse.end()) return;
        sparse[e] = data.size();
        dense.push_back(e);
        data.emplace_back();
    }
    void Remove(Entity e) override {
        auto it = sparse.find(e);
        if (it == sparse.end()) return;
        size_t i = it->second, last = data.size() - 1;
        dense[i] = dense[last]; data[i] = data[last];
        sparse[dense[i]] = i;
        dense.pop_back(); data.pop_back();
        sparse.erase(e);
    }
    bool Has(Entity e) const override { return sparse.find(e) != sparse.end(); }
    T* At(Entity e) { auto it = sparse.find(e); return it == sparse.end() ? nullptr : &data[it->second]; }
};

class Registry {
public:
    Entity Create() { return ++next_; }
    void Destroy(Entity e) {
        for (auto& kv : pools_) kv.second->Remove(e);
    }
    template<class T> Pool<T>& PoolFor() {
        auto it = pools_.find(std::type_index(typeid(T)));
        if (it == pools_.end()) {
            auto p = std::make_unique<Pool<T>>();
            auto* raw = p.get();
            pools_[std::type_index(typeid(T))] = std::move(p);
            return *raw;
        }
        return *static_cast<Pool<T>*>(it->second.get());
    }
    template<class T> T& Add(Entity e, const T& value = T()) {
        Pool<T>& p = PoolFor<T>();
        p.Add(e);
        *p.At(e) = value;
        return *p.At(e);
    }
    template<class T> T* Get(Entity e) { return PoolFor<T>().At(e); }
    template<class T> const Pool<T>& All() { return PoolFor<T>(); }

private:
    Entity next_ = 0;
    std::unordered_map<std::type_index, std::unique_ptr<PoolBase>> pools_;
};

} // namespace c18
