using nvs_handle_t=int;
enum {NVS_READWRITE,ESP_OK=0,ESP_ERR_NVS_NOT_FOUND=1};
static unsigned saved=0,writes=0;
int nvs_open(const char*,int,int* h){*h=1;return 0;}
void nvs_close(int){}
int nvs_commit(int){return 0;}
int nvs_get_u32(int,const char*,unsigned* v){*v=saved;return 0;}
int nvs_set_u32(int,const char*,unsigned v){saved=v;writes++;return 0;}
