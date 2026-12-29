#include "../device/main/keyboard.h"
#include <cassert>
#include <string>

static uint16_t frame[800*480];
static uint16_t masked[800*480];
static void blank(const Keyboard& key) {
    for(char ch:key.value) assert(!ch);
}

int main() {
    Keyboard key;
    Canvas screen{frame};
    bool found[127]={};
    for(int page=0;page<3;page++) {
        for(int row=0;row<5;row++) for(int x=24;x<777;x+=15) {
            key.begin("Network","",64,false);
            if(page==1) key.tap(65,367);
            if(page==2) key.tap(65,433);
            key.tap(x,165+row*66);
            if(*key.value) found[unsigned(*key.value)]=true;
        }
    }
    for(int i=32;i<=126;i++) assert(found[i]);

    key.begin("SSID","",32,false);
    key.tap(57,367); key.tap(38,230); key.tap(38,230);
    assert(!std::strcmp(key.value,"Qq"));
    key.tap(536,432); key.tap(43,172);
    assert(!std::strcmp(key.value,"Q1q"));
    key.tap(720,363);
    assert(!std::strcmp(key.value,"Qq"));
    key.tap(598,432); key.tap(45,172);
    assert(!std::strcmp(key.value,"Qq1"));
    for(int i=0;i<80;i++) key.tap(43,172);
    assert(std::strlen(key.value)==32);
    assert(key.tap(700,432)==1);
    key.clear();
    blank(key);

    key.begin("Password",std::string(66,'W').c_str(),100,true);
    assert(std::strlen(key.value)==64);
    key.draw(screen);
    std::memcpy(masked,frame,sizeof frame);
    key.tap(703,90);
    key.draw(screen);
    assert(std::memcmp(masked,frame,sizeof frame));
    key.tap(700,432);
    key.draw(screen);
    assert(!std::memcmp(masked,frame,sizeof frame));
    key.begin("Password",std::string(64,'q').c_str(),64,true);
    key.draw(screen);
    assert(!std::memcmp(masked,frame,sizeof frame));
    key.tap(62,436);
    key.draw(screen);
    key.tap(615,31);
    blank(key);
    key.tap(45,172);
    assert(key.tap(712,30)==-1);
    blank(key);
    key.begin(nullptr,nullptr,-2,false);
    key.tap(45,172);
    blank(key);
    key.draw(screen);
}
