#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include "../source/control.h"
#include "../source/settings.h"
typedef uint64_t u64;
typedef unsigned Result;
typedef struct { bool open; } SharedMemory;
#define R_FAILED(rc) ((rc)!=0)
static jmp_buf finish;
static int tick,opens,closes,notices,reads;
static _Alignas(8) uint32_t page[1024];
static void shmemClose(SharedMemory *sh){assert(sh->open);sh->open=false;closes++;}
static bool attach(SharedMemory *sh){assert(!sh->open);sh->open=true;opens++;return true;}
static uint32_t *shmemGetAddr(SharedMemory *sh){assert(sh->open);return page;}
static void log_change(bool on,const char *what,u64 pid){(void)on;(void)what;(void)pid;}
static bool notify(int mode){assert(mode==1);notices++;return true;}
static void observe_screen(Screen *s,bool logging){(void)s;(void)logging;assert(0);}
static Result pmdmntGetApplicationProcessId(u64 *pid){
    *pid=tick<46?11:22;
    return tick>=48?0x20f:0;
}
static bool config_mock(Config *c){
    ++reads;
    *c=(Config){.enabled=tick<26 || tick>=30,.notifications=true};
    return tick!=25;
}
#define load_config config_mock
static bool status(Status *s){
    *s=(Status){.version=4,.state=tick==39?8:4,.active=1,.fps10=600};
    return true;
}
static u64 armGetSystemTick(void){return (u64)(tick+(tick>=9?10:0))*19200000;}
static void svcSleepThread(long long delay){
    assert(delay==1000000000LL);
    switch(++tick){
        case 1:page[79]=MAGIC;page[80]=0x10100;break;
        case 8:assert(page[80]==0x10001 && notices==1);break;
        case 10:assert(closes==opens && opens==3);break;
        case 15:assert(opens==4 && notices==1);page[79]=0;break;
        case 20:page[79]=MAGIC;break;
        case 22:assert(opens==5);break;
        case 26:assert(page[80]==0x10001);break;
        case 28:assert(page[80]==0x10100);break;
        case 31:assert(reads==28);break;
        case 40:assert(page[80]==0x10001);break;
        case 46:assert(page[80]==0x10001);page[80]=0x10101;break;
        case 47:assert(page[80]==0x10101 && closes==opens);break;
        case 51:longjmp(finish,1);
    }
}
#define sample_stream(s,on) ((on) && status(s))
#include "../source/loop.h"
int main(void){
    if(!setjmp(finish))run_loop();
    assert(tick==51);
    puts("PASS sleep, stale mapping, I/O pause, disable, exclusion, PID change and HOME");
}
