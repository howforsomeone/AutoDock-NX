#include <initializer_list>
#include <cassert>
#include <cstdio>
#include <cstring>
#define FILEBASE "build/test-recovery.ini"
static int fail=0, calls=0;
static int movefile(const char *from,const char *to){
    ++calls;
    if(fail==calls || (fail==4 && calls>=2))return -1;
    return std::rename(from,to);
}
#define rename movefile
#include "../overlay/settings.hpp"
#undef rename
static void seed(const char *text){
    FILE *f=fopen(FILEBASE,"w");assert(f);fputs(text,f);assert(!fclose(f));
}
int main(){
    remove(FILEBASE ".bak");
    seed("[AutoDock]\nenabled=1\nlogging=0\nnotifications=1\n");
    Settings s;
    assert(s.load());
    for(int i=0;i<10000;i++){
        s.enabled=i&1;s.notifications=i&2;
        assert(s.save());
        Settings copy;
        assert(copy.load() && copy.enabled==s.enabled && copy.notifications==s.notifications && !copy.logging);
    }
    Config c;
    for(int fault : {1,2,4}){
        calls=0;fail=fault;
        s.enabled=false;
        assert(!s.save());
        assert(load_config(&c) && c.enabled==(fault!=4));
        fail=0;
        assert(s.load() && s.enabled==(fault!=4));
        assert(read_config_file(FILEBASE,&c) && c.enabled==(fault!=4));
    }
    s.enabled=true;assert(s.save());
    remove(FILEBASE ".bak");
    assert(!std::rename(FILEBASE,FILEBASE ".bak"));
    assert(load_config(&c) && c.enabled==false);
    fail=4;calls=0;
    assert(s.load() && s.enabled==false);
    assert(read_config_file(FILEBASE ".bak",&c));
    fail=0;
    assert(s.load() && read_config_file(FILEBASE,&c));
    seed("enabled=0\nlogging=0\n");
    assert(s.load() && !s.enabled && s.notifications && !s.logging);
    assert(read_config_file(FILEBASE,&c) && c.enabled==false);
    s.enabled=true;
    assert(s.save() && load_config(&c) && c.enabled);
    s.enabled=false;
    assert(s.save() && load_config(&c) && !c.enabled);
    puts("PASS 10000 saves, rename failures, interrupted save, failed repair, truncation, primary priority");
}
