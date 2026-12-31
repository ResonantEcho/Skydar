#include "live.h"
#include "budget.h"
#include "cJSON.h"
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <ctime>
#include <memory>
#include <initializer_list>
#ifdef ESP_PLATFORM
#include "esp_heap_caps.h"
#include "nvs.h"
#endif

namespace live {
namespace {
constexpr size_t bodyCap = 512 * 1024 + 1;
constexpr size_t recordCap = 8192;
using Buffer = std::unique_ptr<char, decltype(&std::free)>;
using Json = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;

const char* skip(const char* p) {
    return p + std::strspn(p, " \t\r\n");
}

// Identify the flat envelope's ac array. Bound nesting before calling the
// recursive JSON library. Ignore delimiters inside quoted or escaped strings.
bool bounds(const char* body, const char*& begin, const char*& end) {
    const char* p = skip(body);
    if (*p != '{') return false;
    char stack[8];
    int depth = 0;
    for (; *p; p++) {
        if (*p == '"') {
            if (depth == 1 && std::strncmp(p, "\"ac\"", 4) == 0) {
                const char* q = skip(p + 4);
                if (*q == ':') {
                    q = skip(q + 1);
                    if (begin || *q != '[') return false;
                    begin = q + 1;
                }
            }
            for (++p; *p && *p != '"'; ++p) {
                if (*p == '\\') {
                    if (!p[1]) return false;
                    ++p;
                }
            }
            if (!*p) return false;
        } else if (*p == '[' || *p == '{') {
            if (depth >= 8) return false;
            stack[depth++] = *p == '[' ? ']' : '}';
        } else if (*p == ']' || *p == '}') {
            if (!depth || *p != stack[--depth]) return false;
            if (depth == 1 && begin && !end && *p == ']') end = p;
            if (!depth) return begin && end && !*skip(p + 1);
        }
    }
    return false;
}

const cJSON* field(const cJSON* obj, const char* key) {
    return cJSON_GetObjectItemCaseSensitive(obj, key);
}
double number(const cJSON* obj, const char* key) {
    return cJSON_GetNumberValue(field(obj, key));
}
void addRecord(skydar::Frame& f, const cJSON* a, double lat, double lon, double lag) {
    const char* id = cJSON_GetStringValue(field(a, "hex"));
    if (!id) return;
    const char* hex = *id == '~' ? id + 1 : id;
    if (std::strlen(hex) != 6 || std::strspn(hex, "0123456789ABCDEFabcdef") != 6) return;
    const char* flight = cJSON_GetStringValue(field(a, "flight"));
    char label[9]{};
    if (flight) {
        while (*flight == ' ') ++flight;
        size_t n = strnlen(flight, 8);
        while (n && flight[n-1] == ' ') --n;
        std::memcpy(label, flight, n);
    }
    const double alt = number(a, "alt_baro");
    const double age = number(a, "seen_pos");
    const double track = number(a, "track");
    if (!(alt >= -2000 && alt <= 100000 && alt == std::floor(alt) &&
          age >= 0 && age + lag <= 300 && track >= 0 && track <= 360)) return;
    const double gs = number(a, "gs");
    // ADS-B reports knots. Convert before rounding so fractional reports retain precision.
    constexpr double mphPerKnot = 1852.0 / 1609.344;
    const int mph = gs >= 0 && gs <= 5000 ? int(std::lround(gs * mphPerKnot)) : -1;
    skydar::Target* target = nullptr;
    char type[5]{};
    const char* raw=cJSON_GetStringValue(field(a,"t"));
    if(raw && strnlen(raw,sizeof type)<sizeof type) {
        for(int i=0;raw[i];++i)
            type[i]=raw[i]>='a' && raw[i]<='z'?raw[i]-'a'+'A':raw[i];
    }
    if (!skydar::add(f, lat, lon, number(a,"lat"), number(a,"lon"), float(track),
                     float(age+lag), *label ? label : id, int(alt), id, mph,
                     type, &target)) return;

    // Optional readsb metadata. Never truncate a registration into a different one.
    if (const char* reg = cJSON_GetStringValue(field(a,"r"))) {
        const size_t n = strnlen(reg,sizeof target->registration);
        if (n && n < sizeof target->registration && reg[0]!='-' && reg[n-1]!='-' &&
            std::strspn(reg,"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-")==n)
            std::memcpy(target->registration,reg,n+1);
    }
    if (const char* cat = cJSON_GetStringValue(field(a,"category"))) {
        if (cat[0]>='A' && cat[0]<='D' && cat[1]>='0' && cat[1]<='7' && !cat[2])
            std::memcpy(target->category,cat,3);
    }
    // Prefer the barometric rate. GNSS/INS is an independent reported fallback.
    for (const char* key : {"baro_rate","geom_rate"}) {
        const double rate = number(a,key);
        if (rate >= -32768 && rate <= 32768 && rate == std::floor(rate)) {
            target->verticalFpm = int(rate);
            break;
        }
    }
    const double flags = number(a,"dbFlags");
    target->military = flags>=0 && flags<=4294967295.0 && flags==std::floor(flags) &&
                       (std::uint32_t(flags)&1u)!=0;
}

// Parse only the envelope and one aircraft at a time. Cap both envelope
// and individual record size, even over a large metro area.
bool decode(const char* body, double lat, double lon, double now, skydar::Frame& out) {
    const char *begin = nullptr, *end = nullptr;
    if (!bounds(body,begin,end)) return false;
    const size_t prefix = begin-body, tail = std::strlen(end)+1;
    if (prefix + tail > recordCap) return false;
    Buffer header(static_cast<char*>(std::malloc(prefix+tail)),std::free);
    if (!header) return false;
    std::memcpy(header.get(),body,prefix);
    std::memcpy(header.get()+prefix,end,tail);
    Json root(cJSON_ParseWithOpts(header.get(),nullptr,true),cJSON_Delete);
    if (!root || !cJSON_IsArray(field(root.get(),"ac"))) return false;
    double stamp = number(root.get(),"now");
    if (stamp >= 1e12) stamp /= 1000.;
    double lag = now-stamp;
    if (!(lag >= -5 && lag <= 30)) return false;
    if (lag < 0) lag=0;
    skydar::Frame fresh{};
    fresh.snapshot = true;
    fresh.snapshotAge = int(lag);
    fresh.rangeNm = 100;
    const char* p = skip(begin);
    int records = 0;
    while (p < end) {
        if (*p != '{') return false;
        const char* next = nullptr;
        size_t bytes = end-p;
        Json row(cJSON_ParseWithLengthOpts(p,bytes>recordCap ? recordCap : bytes,&next,false),cJSON_Delete);
        if (!row || !cJSON_IsObject(row.get()) || next<=p || next>end) return false;
        addRecord(fresh,row.get(),lat,lon,lag);
        ++records;
        p = skip(next);
        if (p == end) break;
        if (*p != ',') return false;
        p = skip(p+1);
        if (p >= end) return false;
    }
    if (field(root.get(),"total") && number(root.get(),"total")!=records) return false;
    out=fresh;
    return true;
}

#ifdef ESP_PLATFORM
struct Reservation {
    nvs_handle_t handle{};
    skydar::Budget limit{};
    ~Reservation() { if (handle) nvs_close(handle); }
    bool load() {
        if (nvs_open("sky_air",NVS_READWRITE,&handle)!=ESP_OK) return false;
        auto rc=nvs_get_u32(handle,"next",&limit.next);
        return rc==ESP_OK || rc==ESP_ERR_NVS_NOT_FOUND;
    }
    bool commit() {
        return nvs_set_u32(handle,"next",limit.next)==ESP_OK && nvs_commit(handle)==ESP_OK;
    }
};
#endif
} // namespace

#ifdef ESP_PLATFORM
// A single network worker owns the request budget, including retries and
// location changes. Reserve in NVS first, so restarting cannot trigger a burst.
int aircraft(double lat,double lon,skydar::Frame& out,std::uint32_t& retryAt,bool personal) {
    retryAt=0;
    if (!(std::abs(lat)<=90 && std::abs(lon)<=180)) return 400;
    const auto now=std::time(nullptr);
    if (now<1577836800 || now>4102444800LL) return 503;
    // The personal feed has an independent RAM cooldown. Avoid writing
    // flash every 15 seconds. Only this single HTTPS worker calls aircraft().
    static std::uint32_t personalNext=0;
    if(personal) {
        if(now<personalNext) {retryAt=personalNext;return 425;}
        personalNext=now+15;
        Buffer data(static_cast<char*>(heap_caps_malloc(bodyCap,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)),std::free);
        if(!data) return 503;
        char url[112],retry[16]{};
        std::snprintf(url,sizeof url,"https://opendata.adsb.fi/api/v3/lat/%.2f/lon/%.2f/dist/101",lat,lon);
        int code=get(url,data.get(),bodyCap,retry);
        const auto base=std::uint32_t(std::time(nullptr));
        if(code==429) {
            skydar::Budget delay;
            delay.throttle(base,retry);
            personalNext=retryAt=delay.next;
        }
        if(code!=200) return code;
        return decode(data.get(),lat,lon,double(base),out) ? 200 : 502;
    }
    Reservation budget;
    if (!budget.load()) return 503;
    if (!budget.limit.reserve(now)) {
        retryAt=budget.limit.next;
        return 425;
    }
    Buffer data(static_cast<char*>(heap_caps_malloc(bodyCap,MALLOC_CAP_SPIRAM|MALLOC_CAP_8BIT)),std::free);
    if (!data || !budget.commit()) return 503;
    // Add one mile to cover rounding the center to 0.01 degrees.
    char url[112];
    std::snprintf(url,sizeof url,"https://api.adsb.lol/v2/point/%.2f/%.2f/101",lat,lon);
    char retry[16]{};
    int code=get(url,data.get(),bodyCap,retry);
    if (code==429) {
        // The public API has a daily window. Reject unbounded retry values.
        const auto received=std::time(nullptr);
        const auto base=received>=now && received<=4102444800LL ? received : now;
        budget.limit.throttle(base,retry);
        if(budget.limit.next>base+86400) budget.limit.next=base+86400;
        if (!budget.commit()) return 503;
        retryAt=budget.limit.next;
    }
    if (code!=200) return code;
    return decode(data.get(),lat,lon,double(std::time(nullptr)),out) ? 200 : 502;
}
#endif
} // namespace live
