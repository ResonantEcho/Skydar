#pragma once
#include <cstddef>
#include <cstdint>
#include "conditions.h"
#include "traffic.h"
namespace live {
inline constexpr char autoLocation[]="Auto by IP";
bool resolve(const char* input,double& lat,double& lon,char* city,size_t cap,bool localOnly=false);
int get(const char* url,char* out,size_t cap);
int get(const char* url,char* out,size_t cap,char (&retry)[16]);
bool weather(double lat,double lon,skydar::Conditions& out);
int aircraft(double lat,double lon,skydar::Frame& out,std::uint32_t& retryAt,bool personal);
}
