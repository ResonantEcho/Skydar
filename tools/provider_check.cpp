// Optional public endpoint integration test. One request per service, no secrets.
#include "../device/main/aircraft.cpp"
#include <curl/curl.h>
#include <string>

namespace live {
int get(const char* url,char* out,size_t cap) {
    CURL* c=curl_easy_init();
    if(!c) return -1;
    std::string bytes;
    struct Sink { std::string& bytes; size_t cap; } sink{bytes,cap};
    auto append=+[](char* ptr,size_t size,size_t n,void* ctx)->size_t {
        auto& s=*static_cast<Sink*>(ctx);
        if(s.bytes.size()+size*n>=s.cap) return 0;
        s.bytes.append(ptr,size*n);
        return size*n;
    };
    curl_easy_setopt(c,CURLOPT_URL,url);
    curl_easy_setopt(c,CURLOPT_TIMEOUT,20L);
    curl_easy_setopt(c,CURLOPT_USERAGENT,"Skydar/1.0 (github.com/ResonantEcho/Skydar)");
    curl_easy_setopt(c,CURLOPT_WRITEFUNCTION,append);
    curl_easy_setopt(c,CURLOPT_WRITEDATA,&sink);
    auto err=curl_easy_perform(c);
    long http=0;
    curl_easy_getinfo(c,CURLINFO_RESPONSE_CODE,&http);
    curl_easy_cleanup(c);
    std::printf("HTTP %ld, %zu bytes, %s\n",http,bytes.size(),curl_easy_strerror(err));
    if(err) return -1;
    std::memcpy(out,bytes.c_str(),bytes.size()+1);
    return int(http);
}
}
int main() {
    double lat=0,lon=0;
    char city[48]{};
    bool geo=live::resolve("San Francisco, CA",lat,lon,city,sizeof city);
    std::printf("Geocoding %s\n",geo?city:"failed");
    lat=37.62; lon=-122.38; // SFO
    skydar::Conditions wx{};
    const bool complete=live::weather(lat,lon,wx);
    std::printf("Forecast %s, AQI %s\n",wx.weatherTime?"OK":"failed",wx.airTime?"OK":"failed");
    std::unique_ptr<char[]> data(new char[live::bodyCap]);
    skydar::Frame f;
    bool traffic=live::get("https://api.adsb.lol/v2/point/37.62/-122.38/101",data.get(),live::bodyCap)==200 &&
                 live::decode(data.get(),lat,lon,std::time(nullptr),f);
    std::printf("Aircraft %s (%d tracks)\n",traffic?"OK":"failed",f.count);
    // Measure optional metadata on the same response, without logging identifiers.
    if(traffic) {
        live::Json result(cJSON_Parse(data.get()),cJSON_Delete);
        auto rows=live::field(result.get(),"ac");
        int gs=0,ias=0,tas=0;
        int category=0,type=0,flags=0,military=0;
        const cJSON* row=nullptr;
        cJSON_ArrayForEach(row,rows) {
            const char* code=cJSON_GetStringValue(live::field(row,"category"));
            const char* model=cJSON_GetStringValue(live::field(row,"t"));
            gs+=cJSON_IsNumber(live::field(row,"gs"));
            ias+=cJSON_IsNumber(live::field(row,"ias"));
            tas+=cJSON_IsNumber(live::field(row,"tas"));
            auto bits=live::field(row,"dbFlags");
            if(code && std::strlen(code)==2 && code[1]>='1' && code[1]<='7') ++category;
            if(model && *model) ++type;
            if(cJSON_IsNumber(bits)) {
                ++flags;
                if(bits->valueint & 1) ++military;
            }
        }
        std::printf("Speeds gs=%d ias=%d tas=%d\n",gs,ias,tas);
        std::printf("Metadata rows=%d category=%d type=%d dbFlags=%d military=%d\n",
                    cJSON_GetArraySize(rows),category,type,flags,military);
    }
    // One-off personal compatibility sample. No raw aircraft records are logged.
    skydar::Frame sample{};
    int code=live::get("https://opendata.adsb.fi/api/v3/lat/37.62/lon/-122.38/dist/101",data.get(),live::bodyCap);
    bool ok=code==200 && live::decode(data.get(),lat,lon,std::time(nullptr),sample);
    std::printf("https://adsb.fi/ v3 HTTP %d parser=%d count=%d\n",code,int(ok),sample.count);
    if(code==200 && !ok) {
        live::Json result(cJSON_Parse(data.get()),cJSON_Delete);
        if(result) std::printf("Envelope ac=%d now=%.0f total=%.0f\n",cJSON_GetArraySize(live::field(result.get(),"ac")),live::number(result.get(),"now"),live::number(result.get(),"total"));
    }
    return !(traffic && geo && complete && wx.weatherTime && wx.airTime);
}
