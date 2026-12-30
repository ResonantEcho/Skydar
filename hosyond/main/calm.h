#pragma once
// This header follows the primitives and condition definitions in weather.h.
namespace art {
constexpr int width=208,height=220,area=width*height;
enum Tile { Sun, Moon, Partly, MoonCloud, Overcast, Fog, Wet, Storm, Bolt, FogNight, Count };
static_assert(Count*area*2==915200);
#if defined(SKYDAR_DEVICE) || defined(SKYDAR_TILE_TEST)
extern "C" const uint16_t skydar_weather[];
#endif

inline Tile choose(const forecast_art::Scene& scene) {
    if(scene.storm()) return Storm;
    if(scene.snow() || scene.rain()) return Wet;
    if(scene.fog()) return scene.night?FogNight:Fog;
    if(scene.code==0) return scene.night?Moon:Sun;
    if(scene.code==1 || scene.code==2) return scene.night?MoonCloud:Partly;
    return Overcast;
}

inline void paint(Canvas& c,const skydar::Conditions& a,unsigned ms){
    forecast_art::Scene scene{a.code,a.nightSky,ms};
    const bool wet=scene.rain()||scene.snow();
    c.gradient(20,80,368,314,22,a.nightSky?0x04162d:wet?0x132b4b:0x094370,0x061329);
    const unsigned phase=ms%8700;
    int flash=phase>=8040?int(95*std::exp(-(phase-8040)/155.f)):0;
#if defined(SKYDAR_DEVICE) || defined(SKYDAR_TILE_TEST)
    if(skydar_weather[7]==0x2137) {
        const auto tile=choose(scene);
        const auto* src=skydar_weather+8+tile*area;
        const bool dim=a.nightSky && (tile==Wet || tile==Overcast || tile==Storm);
        for(int y=0;y<height;y++) {
            auto dst=c.pixels+(y+83)*800+175;
            if(!c.night && !dim && !(tile==Storm && flash)) {
                std::memcpy(dst,src+y*width,width*2);
                continue;
            }
            for(int x=0;x<width;x++) {
                const int i=y*width+x;
                auto unpack=[](unsigned p){return ((p&0xf800)<<8)|((p&0x07e0)<<5)|((p&31)<<3);};
                unsigned rgb=unpack(src[i]);
                if(tile==Storm && flash) rgb=Canvas::mix(rgb,unpack(src[area+i]),flash,100);
                if(dim) rgb=Canvas::mix(rgb,0x061329,1,3);
                dst[x]=c.ink(rgb);
            }
        }
    } else
#endif
    {
        // Generic builds, including the RAM demo, contain no external artwork.
        forecast_art::Scene still{a.code,a.nightSky,0};
        still.sky(c);
        if(scene.fog()) for(int i=0;i<5;i++)
            c.round(222+i%2*14,195+13*i,125-i*7,5,2,0xbed7e8);
        if(scene.storm() && flash) {
            unsigned col=Canvas::mix(0x43628c,0xffef9a,flash,100);
            c.line(290,175,272,205,col,4);
            c.line(272,205,290,201,col,4);
            c.line(290,201,274,231,col,3);
        }
    }
    // Keep the art fixed. Accumulate soft particles over the actual sky.
    auto glint=[&](float x,float y,float strength){
        int ix=int(x),iy=int(y);
        if(ix<196 || ix>=380 || iy<183 || iy>299)return;
        for(int j=0;j<2;j++)for(int i=0;i<2;i++){
            auto& px=c.pixels[(iy+j)*800+ix+i];
            float f=strength*(1-std::abs(ix+i-x))*(1-std::abs(iy+j-y));
            int r=(px>>11)*8,g=((px>>5)&63)*4,b=(px&31)*8;
            px=Canvas::color((int(r+(195-r)*f)<<16)|(int(g+((c.night?155:225)-g)*f)<<8)|int(b+((c.night?95:255)-b)*f));
        }
    };
    if(wet) for(unsigned i=1;i<=(scene.snow()?36u:scene.storm()?42u:65u);i++){
        unsigned state=i*7919;
        auto rnd=[&](){state^=state<<13;state^=state>>17;state^=state<<5;return (state&65535)/65536.f;};
        float depth=rnd(),base=210+129*rnd(),start=rnd(),off=10*rnd();
        float speed=scene.snow()?13+depth*12:58+depth*36;
        float u=std::fmod(start+speed*((ms%3600000)*.001f)/104.f,1.f);
        float y=190+104*u;
        float fade=std::min({1.f,u*5,(1-u)*4});
        float opacity=fade*(.16f+.45f*depth);
        if(scene.snow()){
            float x=base+7*u+4*std::sin(off+(ms%3600000)*.0013f);
            glint(x,y,opacity);
            if(depth>.45f){
                glint(x+1,y,opacity*.66f);glint(x,y+1,opacity*.66f);
                glint(x+1,y+1,opacity*.45f);
            }
        }else{
            int len=int(6+depth*9);
            for(int k=0;k<len;k++){
                float v=y+k;
                glint(base+(v-190)*.14f,v,opacity*(k+1)/len*.72f);
            }
        }
    }
    c.box(44,305,320,1,0x214567);
}
}
