#include <algorithm>
#include <chrono>
#include <cstdint>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <vector>
using U = std::uint64_t;
struct Object {
    U x = 0;
    virtual void update() = 0;
    virtual ~Object() = default;
};
struct Moving final : Object {
    U v;
    explicit Moving(U speed) : v(speed) {}
    void update() override { x += v; }
};
struct Static final : Object { void update() override {} };
struct Oop {
    std::vector<std::unique_ptr<Object>> objects;
    Oop(std::size_t n, unsigned pct) {
        objects.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            if (i % 100 < pct) objects.push_back(std::make_unique<Moving>(i % 7 + 1));
            else objects.push_back(std::make_unique<Static>());
        }
    }
    void update() { for (auto& o : objects) o->update(); }
    U sum() const { U s = 0; for (const auto& o : objects) s += o->x; return s; }
};
struct Ecs {
    std::vector<U> x, v;
    Ecs(std::size_t n, unsigned pct) : x(n, 0) {
        for (std::size_t i = 0; i < n; ++i)
            if (i % 100 < pct) { ids.push_back(i); v.push_back(i % 7 + 1); }
    }
    std::vector<std::size_t> ids;
    void update() { for (std::size_t j = 0; j < ids.size(); ++j) x[ids[j]] += v[j]; }
    U sum() const { U s = 0; for (U p : x) s += p; return s; }
};
template<class T> double measure(T& world, U expected) {
    constexpr int frames = 100;
    for (int i = 0; i < 10; ++i) world.update();
    const auto start = std::chrono::steady_clock::now();
    for (int i = 0; i < frames; ++i) world.update();
    const auto stop = std::chrono::steady_clock::now();
    if (world.sum() != expected * (frames + 10)) throw std::runtime_error("checksum mismatch");
    return std::chrono::duration<double, std::micro>(stop-start).count()/frames;
}
int main() {
    std::cout << "n,moving_pct,trial,oop_us,ecs_us\n";
    for (std::size_t n : {1000, 10000, 100000}) for (unsigned pct : {10, 100}) {
        U expected = 0;
        for (std::size_t i = 0; i < n; ++i) if (i % 100 < pct) expected += i % 7 + 1;
        for (int r = 0; r < 9; ++r) {
            Oop a(n, pct); Ecs b(n, pct);
            double t1, t2;
            if (r % 2 == 0) { t1 = measure(a, expected); t2 = measure(b, expected); }
            else { t2 = measure(b, expected); t1 = measure(a, expected); }
            std::cout << n << ',' << pct << ',' << r+1 << ',' << t1 << ',' << t2 << '\n';
        }
    }
}
