#include <cstdio>
#include <cstring>
#include <cassert>
#include <cerrno>
#define FILEBASE "build/edge.ini"
static int fail=0;
static FILE *open_mock(const char *name,const char *mode){
 if(fail && !strcmp(name,FILEBASE) && *mode=='r'){--fail;errno=EIO;return nullptr;}
 return std::fopen(name,mode);
}
#define fopen open_mock
#include "../overlay/settings.hpp"
#undef fopen
const char *on="[AutoDock]\nenabled=1\nlogging=1\nnotifications=1\n";
const char *off="[AutoDock]\nenabled=0\nlogging=1\nnotifications=1\n";
void seed(const char *p,const char *s,size_t n=999){
 FILE *f=fopen(p,"w");assert(f);fwrite(s,1,n>strlen(s)?strlen(s):n,f);assert(!fclose(f));
}
int main(){
 Config c={};Settings s;
 for(size_t i=0;i<strlen(off)-1;i++){
   seed(FILEBASE ".bak",on);seed(FILEBASE,off,i);
   assert(load_config(&c)&&!c.enabled&&c.logging&&c.notifications);assert(s.load()&&!s.enabled);
   assert(read_config_file(FILEBASE,&c)&&!c.enabled);
 }
 printf("truncated prefixes PASS %zu\n",strlen(off)-1);
 seed(FILEBASE,off);seed(FILEBASE ".bak",on);fail=1;
 bool ok=s.load();assert(read_config_file(FILEBASE,&c));
 assert(ok&&!s.enabled&&!c.enabled);
 printf("transient read failure: original enabled=0 backup=1 load=%d overlay enabled=%d disk enabled=%d\n",ok,s.enabled,c.enabled);
 seed(FILEBASE,"");remove(FILEBASE ".bak");
 bool loaded=s.load();bool saved=s.save();
 assert(!loaded&&!saved);
 printf("empty config without backup: load=%d save=%d\n",loaded,saved);

 int overwritten=0;
 for(int i=0;i<8;i++)for(int j=0;j<8;j++)if(i!=j){
   char buf[100];
   for(int k=0;k<2;k++){
     int v=k?j:i;
     sprintf(buf,"[AutoDock]\nenabled=%d\nlogging=%d\nnotifications=%d\n",v&1,v>>1&1,v>>2&1);
     seed(k?FILEBASE ".bak":FILEBASE,buf);
   }
   fail=1;assert(s.load()&&read_config_file(FILEBASE,&c));
   assert((c.enabled+2*c.logging+4*c.notifications)==i);
   fail=1;assert(load_config(&c) && (c.enabled+2*c.logging+4*c.notifications)==i);
   fail=2;assert(!load_config(&c));
   fail=2;assert(!s.load());
   fail=2;assert(!s.save());
   assert(read_config_file(FILEBASE,&c) && (c.enabled+2*c.logging+4*c.notifications)==i);
   overwritten+=(c.enabled+2*c.logging+4*c.notifications==j);
 }
 printf("stale backup overwrote valid primary %d/56 injected first-read failures\n",overwritten);
}
