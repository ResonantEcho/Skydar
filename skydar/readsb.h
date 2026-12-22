#pragma once
#include "traffic.h"
#include <ArduinoJson.h>
#include <cstdlib>

namespace skydar {
namespace detail {
// Cap the filtered JSON heap even for an input with many tiny objects.
class FeedHeap final : public ArduinoJson::Allocator {
    struct alignas(std::max_align_t) Header { size_t size; };
    size_t freeBytes = 128 * 1024;
public:
    void* allocate(size_t n) override { return reallocate(nullptr, n); }
    void deallocate(void* p) override {
        if (!p) return;
        auto* h = static_cast<Header*>(p) - 1;
        freeBytes += h->size;
        std::free(h);
    }
    void* reallocate(void* p, size_t n) override {
        if (!n) { deallocate(p); return nullptr; }
        auto* old = p ? static_cast<Header*>(p) - 1 : nullptr;
        const size_t available = freeBytes + (old ? old->size : 0);
        if (n > available || n + sizeof(Header) > available) return nullptr;
        auto* h = static_cast<Header*>(std::realloc(old, n + sizeof(Header)));
        if (!h) return nullptr;
        h->size = n + sizeof(Header);
        freeBytes = available - h->size;
        return h + 1;
    }
};


// Preserve the previous frame on failure. The caller marks it offline.
inline bool decodeFeed(Frame& out, const char* data, size_t len, double lat, double lon, double now, bool publicV2) {
    const char* list = publicV2 ? "ac" : "aircraft";
    if (!data || !len || len > 256 * 1024 || !std::isfinite(now) ||
        now < 1577836800 || now > 4102444800 || !(std::abs(lat) <= 90 &&
        std::abs(lon) <= 180 && out.rangeNm > 0 && std::isfinite(out.rangeNm))) return false;

    detail::FeedHeap heap;
    ArduinoJson::JsonDocument filter(&heap), doc(&heap);
    filter["now"] = true;
    const char* keys[] = {"hex", "flight", "lat", "lon", "track", "seen_pos", "alt_baro"};
    for (auto key : keys) filter[list][0][key] = true;
    if (filter.overflowed() || ArduinoJson::deserializeJson(doc, data, len,
        ArduinoJson::DeserializationOption::Filter(filter),
        ArduinoJson::DeserializationOption::NestingLimit(8)) || doc.overflowed()) return false;
    if (!doc["now"].is<double>() || !doc[list].is<ArduinoJson::JsonArrayConst>()) return false;
    double stamp = doc["now"].as<double>();
    // Accept Unix seconds or milliseconds in v2 responses, never infer age from receipt.
    if (publicV2 && stamp >= 1e12) stamp /= 1000.0;
    const double lag = now - stamp;
    if (!(lag >= -5 && lag <= 30)) return false;

    Frame fresh{};
    fresh.rangeNm = out.rangeNm;
    fresh.snapshot = publicV2;
    fresh.snapshotAge = publicV2 ? int(lag > 0 ? lag : 0) : -1;
    for (ArduinoJson::JsonObjectConst a : doc[list].as<ArduinoJson::JsonArrayConst>()) {
        if (!a["lat"].is<double>() || !a["lon"].is<double>() ||
            !a["track"].is<float>() || !a["seen_pos"].is<float>() ||
            !a["alt_baro"].is<int>()) continue;
        const float age = a["seen_pos"].as<float>();
        if (!(age >= 0 && age <= 300)) continue;
        const char* id = a["flight"].as<const char*>();
        while (id && *id == ' ') ++id;
        if (!id || !*id) id = a["hex"].as<const char*>();
        if (!id || !*id) continue;
        add(fresh, lat, lon, a["lat"].as<double>(), a["lon"].as<double>(),
            a["track"].as<float>(), age + float(lag > 0 ? lag : 0), id, a["alt_baro"].as<int>(),
            a["hex"].as<const char*>());
    }
    out = fresh;
    return true;
}
} // namespace detail

inline bool decode(Frame& out, const char* data, size_t len, double lat, double lon, double now) {
    return detail::decodeFeed(out, data, len, lat, lon, now, false);
}

inline bool decodePublic(Frame& out, const char* data, size_t len, double lat, double lon, double now) {
    return detail::decodeFeed(out, data, len, lat, lon, now, true);
}
} // namespace skydar
