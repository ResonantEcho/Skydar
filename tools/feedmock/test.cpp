// Host-only. Build with ESP_PLATFORM defined and this directory on the include path.
#include "aircraft.cpp"
#include <cassert>
#include <string>
static int requests=0;
static bool fast=true;
int live::get(const char* url,char* out,size_t cap,char (&retry)[16]){
  requests++;
  assert(std::string(url).find(fast?"https://opendata.adsb.fi/api/v3/lat/37.62/lon/-122.38/dist/101":"https://api.adsb.lol/v2/point/37.62/-122.38/101")==0);
  if(!fast){std::strcpy(retry,"720");return 429;}
  std::snprintf(out,cap,"{\"ac\":[],\"now\":%lld}",(long long)std::time(nullptr));
  return 200;
}
int main(){
 unsigned r=0;skydar::Frame f;
 auto run=[&]{return live::aircraft(37.62,-122.38,f,r,fast);};
 assert(run()==200 && f.snapshot && writes==0);
 assert(run()==425 && r>=std::time(nullptr)+13 && writes==0);
 fast=false;assert(run()==429 && writes==2 && saved>=std::time(nullptr)+719);
 assert(run()==425 && r==saved);
 fast=true;assert(run()==425 && requests==2 && writes==2);
 puts("Separate rate limits, request URLs, retry and flash writes passed");
}
