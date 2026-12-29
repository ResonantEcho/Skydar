#pragma once
#include <stdint.h>
namespace net {
enum State { Idle, Scanning, Joining, Online, Failed, Unavailable };
struct AccessPoint { char ssid[33]; int rssi; bool supported; };
struct Status {
    State state;
    char ssid[33], ip[16], saved[33], message[80];
    AccessPoint aps[24];
    int count;
    bool canSave;
};
void start();
void read(Status& out);
bool scan();
bool join(const char* ssid,const char* password);
bool save();
bool forget();
bool reconnect();
}
