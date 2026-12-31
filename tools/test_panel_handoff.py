"""Exercise actual RC21 handoff and gesture freshness with mocked RTOS calls."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


class PanelHandoff(unittest.TestCase):
    @unittest.skipUnless(shutil.which("cc"), "requires a host C compiler")
    def test_frame_ownership_and_stale_input(self):
        root = Path(__file__).resolve().parents[1] / "hosyond/main"
        panel = (root / "panel.c").read_text().split("esp_err_t start_rgb")[0]
        panel = "\n".join(line for line in panel.splitlines() if not line.startswith('#include "'))
        main = (root / "main.c").read_text()
        gesture = main[main.index("typedef struct { int x,y,u,v;"):main.index("static bool poll_touch")]
        take = main[main.index("static bool take_release"):main.index("\n#endif", main.index("static bool take_release"))]
        source = r"""
#include <stdint.h>
#include <assert.h>
#define SKYDAR_DEVICE 1
#define pdTRUE 1
#define pdFALSE 0
#define pdMS_TO_TICKS(n) (n)
typedef int SemaphoreHandle_t,BaseType_t,esp_lcd_panel_handle_t;
static int signal,waited,received;
void xSemaphoreGive(int s){signal++;}
void xSemaphoreGiveFromISR(int s,int *higher){signal++;*higher=1;}
void xSemaphoreTake(int s,int n){waited=n;}
void vTaskDelay(int n){waited=n;}
void render_frame(uint16_t *p,unsigned ms){p[0]=ms;}
""" + panel + "\n" + gesture + r"""
static int releases;
int64_t esp_timer_get_time(void){return 900000;}
int xQueueReceive(int q,Gesture* g,int timeout){
    if(received>=2)return 0;
    g->at=received++ ? 650000 : 649999;
    return 1;
}
""" + take + r"""
int main(void){
    Gesture g;
    assert(take_release(&g) && g.at==650000 && !take_release(&g));
    uint16_t first[2]={10,11},second[2]={20,21},value;
    buffers[0]=first; buffers[1]=second;
    panel_wait(); assert(waited==2);
    wake=1;
    panel_wait(); assert(waited==30);
    assert(present(30) && !present(40));
    assert(!fill(0,&value,1,2,0) && value==11 && signal==0);
    assert(fill(0,&value,0,2,0) && value==30 && signal==1);
    assert(!fill(0,&value,0,2,0) && value==30 && radar_repeats()==1);
    assert(present(50) && first[0]==50 && second[0]==30);
    assert(fill(0,&value,0,2,0) && value==50 && signal==2);
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            exe = Path(tmp) / "test"
            subprocess.run(["cc", "-std=c11", "-x", "c", "-", "-o", str(exe)],
                           input=source, text=True, check=True)
            subprocess.run([str(exe)], check=True, timeout=5)
