"""Exercise the S3 touch polling loop on a host with a simulated GT911."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest

STUBS = r"""#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <assert.h>
typedef int i2c_master_bus_handle_t,i2c_master_dev_handle_t,esp_err_t;
typedef struct {int dev_addr_length,device_address,scl_speed_hz;} i2c_device_config_t;
enum {ESP_OK=0,I2C_ADDR_BIT_LEN_7=7};
static int64_t clock_us=0;
static unsigned attempts,frames,resets,gestures,clears;
int64_t esp_timer_get_time(void){return clock_us;}
void delay_ms(int ms){clock_us+=1000*ms;}
void reset_touch(void){resets++;}
bool present(unsigned t){frames++;return true;}
void release_touch(int x,int y,int u,int v){assert(x==12&&y==11&&u==12&&v==11);gestures++;}
int i2c_master_bus_reset(int b){return 0;}
int i2c_master_bus_add_device(int b,i2c_device_config_t*c,int*d){*d=1;return 0;}
int i2c_master_transmit_receive(int d,const uint8_t*r,int n,uint8_t*data,int size,int timeout){
 ++attempts;
 if(attempts==2||attempts==3||attempts==4)return 1;
 data[0]=attempts>13?0:0x80;
 if(attempts==1||attempts==5||attempts==7||attempts==9||attempts==12){
    data[0]=0x81;data[2]=attempts;data[3]=0;data[4]=11;data[5]=0;
 }
 return 0;
}
int i2c_master_transmit(int d,const uint8_t*r,int n,int timeout){clears++;return attempts==8?1:0;}
"""
CHECK = r"""int main(void){
 assert(track(0)==ESP_OK);assert(resets==1);assert(gestures==1);assert(clears==10);assert(frames>=1200);
 printf("Touch fault test: %u frames %u valid tap, %u reset\n",frames,gestures,resets);
}
"""


class TouchRecovery(unittest.TestCase):
    @unittest.skipUnless(shutil.which("cc"), "requires a host C compiler")
    def test_read_and_ack_faults(self):
        driver = (Path(__file__).resolve().parents[1] / "hosyond/main/main.c").read_text()
        # The time-limited RAM build exercises the same loop as the flash build.
        functions = [driver[driver.index("typedef struct {"):driver.index("static bool poll_touch(")]]
        for signature in ("static unsigned le16(", "static bool poll_touch(", "static esp_err_t track("):
            start = driver.index(signature)
            functions.append(driver[start:driver.index("\n}", start)+2])
        with tempfile.TemporaryDirectory() as tmp:
            source = Path(tmp) / "test.c"
            source.write_text("\n".join([STUBS, *functions, CHECK]))
            exe = Path(tmp) / "test"
            subprocess.run(["cc", "-std=c11", str(source), "-o", str(exe)], check=True)
            subprocess.run([str(exe)], check=True, timeout=10)
