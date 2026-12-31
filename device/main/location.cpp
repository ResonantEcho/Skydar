#include "../../hosyond/main/valley_places.h"
#include "live.h"
#include "cJSON.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <strings.h>
#include <memory>
#include <new>

namespace live {
namespace {
char* trim(char* s) {
    while(*s==' ') ++s;
    size_t n=std::strlen(s);
    while(n && s[n-1]==' ') s[--n]=0;
    return s;
}
const char* state(const char* s) {
    static const char* const items[]={
        "ALAlabama","AKAlaska","AZArizona","ARArkansas","CACalifornia","COColorado","CTConnecticut",
        "DEDelaware","DCDistrict of Columbia","FLFlorida","GAGeorgia","HIHawaii","IDIdaho","ILIllinois",
        "INIndiana","IAIowa","KSKansas","KYKentucky","LALouisiana","MEMaine","MDMaryland","MAMassachusetts",
        "MIMichigan","MNMinnesota","MSMississippi","MOMissouri","MTMontana","NENebraska","NVNevada",
        "NHNew Hampshire","NJNew Jersey","NMNew Mexico","NYNew York","NCNorth Carolina","NDNorth Dakota",
        "OHOhio","OKOklahoma","OROregon","PAPennsylvania","RIRhode Island","SCSouth Carolina",
        "SDSouth Dakota","TNTennessee","TXTexas","UTUtah","VTVermont","VAVirginia","WAWashington",
        "WVWest Virginia","WIWisconsin","WYWyoming","PRPuerto Rico"};
    for(auto item:items)
        if((std::strlen(s)==2 && !strncasecmp(s,item,2)) || !strcasecmp(s,item+2)) return item;
    return nullptr;
}
bool coords(double lat,double lon) {
    return std::isfinite(lat) && std::isfinite(lon) && std::abs(lat)<=90 && std::abs(lon)<=180;
}
const char* value(cJSON* r,const char* key) {
    auto p=cJSON_GetObjectItemCaseSensitive(r,key);
    return cJSON_IsString(p)?p->valuestring:"";
}
bool safeJson(const char* text) {
    int depth=0;
    bool quoted=false;
    for(auto p=text;*p;++p) {
        if(quoted && *p=='\\' && p[1]) ++p;
        else if(*p=='"') quoted=!quoted;
        else if(!quoted && (*p=='[' || *p=='{')) { if(++depth>5) return false; }
        else if(!quoted && (*p==']' || *p=='}')) { if(--depth<0) return false; }
    }
    return !depth && !quoted;
}
}

bool resolve(const char* input,double& lat,double& lon,char* city,size_t cap,bool localOnly) {
    if(!input || !city || cap<2 || strnlen(input,65)>64) return false;
    if(!std::strcmp(input,autoLocation)) {
        if(localOnly) return false;
        char body[1536];
        if(get("https://ipwho.is/?fields=success,latitude,longitude,city",body,sizeof body)!=200 ||
           !safeJson(body)) return false;
        std::unique_ptr<cJSON,decltype(&cJSON_Delete)> root(cJSON_ParseWithOpts(body,nullptr,true),cJSON_Delete);
        if(!cJSON_IsTrue(cJSON_GetObjectItemCaseSensitive(root.get(),"success"))) return false;
        auto x=cJSON_GetObjectItemCaseSensitive(root.get(),"latitude");
        auto y=cJSON_GetObjectItemCaseSensitive(root.get(),"longitude");
        if(!cJSON_IsNumber(x) || !cJSON_IsNumber(y) || !coords(x->valuedouble,y->valuedouble) ||
           (x->valuedouble==0 && y->valuedouble==0)) return false;
        const char* name=value(root.get(),"city");
        bool ascii=*name;
        for(const char* p=name;*p;p++) if(*p<32 || *p>126) ascii=false;
        char label[48];
        if(ascii) std::snprintf(label,sizeof label,"IP: %.24s",name);
        else std::snprintf(label,sizeof label,"IP: %.2f, %.2f",x->valuedouble,y->valuedouble);
        if(std::strlen(label)>=cap) return false;
        lat=x->valuedouble; lon=y->valuedouble;
        std::strcpy(city,label);
        return true;
    }
    char local[65];
    std::strcpy(local,input);
    char* term=trim(local);
    if(!*term) return false;
    bool zip=std::strlen(term)==5 && std::strspn(term,"0123456789")==5;
    char* comma=std::strchr(term,',');
    const char* region=nullptr;
    if(comma) {
        *comma=0;
        term=trim(term);
        char* suffix=trim(comma+1);
        if(!*term || !*suffix) return false;
        char* end;
        double a=std::strtod(term,&end);
        if(end!=term) {
            if(*end) return false;
            double b=std::strtod(suffix,&end);
            if(*end || !coords(a,b)) return false;
            char label[48];
            int n=std::snprintf(label,sizeof label,"%.4f, %.4f",a,b);
            if(n<=0 || size_t(n)>=cap) return false;
            lat=a; lon=b; std::strcpy(city,label); return true;
        }
        region=state(suffix);
        if(!region) return false;
    }
    // A state qualifier avoids silently relocating ambiguous names.
    if(region && !strncmp(region,"CA",2)) {
        for(const auto& p:valley::places) if(!strcasecmp(term,p.name)) {
            if(std::strlen(p.name)+5>cap) return false;
            std::snprintf(city,cap,"%s, CA",p.name);
            lat=p.lat; lon=p.lon;
            return true;
        }
    }
    if(localOnly) return false;
    char query[193];
    char* p=query;
    for(const unsigned char* c=reinterpret_cast<unsigned char*>(term);*c;++c) {
        if((*c>='a' && *c<='z') || (*c>='A' && *c<='Z') || (*c>='0' && *c<='9')) *p++=*c;
        else { std::snprintf(p,4,"%%%02X",*c); p+=3; }
    }
    *p=0;
    char url[352];
    std::snprintf(url,sizeof url,"https://geocoding-api.open-meteo.com/v1/search?name=%s&count=10&language=en&format=json%s",
                  query,zip||region?"&countryCode=US":"");
    constexpr size_t bytes=16384;
    std::unique_ptr<char[]> body(new(std::nothrow) char[bytes]);
    if(!body || get(url,body.get(),bytes)!=200 || !safeJson(body.get())) return false;
    std::unique_ptr<cJSON,decltype(&cJSON_Delete)> root(cJSON_ParseWithOpts(body.get(),nullptr,true),cJSON_Delete);
    auto results=cJSON_GetObjectItemCaseSensitive(root.get(),"results");
    if(!cJSON_IsArray(results) || cJSON_GetArraySize(results)>10) return false;
    cJSON* match=nullptr;
    for(auto r=results->child;r;r=r->next) {
        bool us=!std::strcmp(value(r,"country_code"),"US");
        if(!*value(r,"name") || !*value(r,"country_code") || ((zip||region)&&!us)) continue;
        if(region && strcasecmp(value(r,"admin1"),region+2)) continue;
        if(zip) {
            bool ok=false;
            auto codes=cJSON_GetObjectItemCaseSensitive(r,"postcodes");
            if(cJSON_IsArray(codes)) for(auto code=codes->child;code;code=code->next)
                if(cJSON_IsString(code) && !std::strcmp(code->valuestring,term)) ok=true;
            if(!ok) continue;
        } else if(strcasecmp(value(r,"name"),term)) continue;
        if(match) return false; // Do not pick the first Springfield.
        match=r;
    }
    if(!match) return false;
    auto a=cJSON_GetObjectItemCaseSensitive(match,"latitude");
    auto b=cJSON_GetObjectItemCaseSensitive(match,"longitude");
    if(!cJSON_IsNumber(a) || !cJSON_IsNumber(b) || !coords(a->valuedouble,b->valuedouble)) return false;
    const char* code=value(match,"country_code");
    const char* st=!std::strcmp(code,"US")?state(value(match,"admin1")):nullptr;
    const char* name=value(match,"name");
    if(std::strlen(name)+5>cap) return false;
    std::snprintf(city,cap,"%s, %.2s",name,st?st:code);
    lat=a->valuedouble; lon=b->valuedouble; return true;
}
}
