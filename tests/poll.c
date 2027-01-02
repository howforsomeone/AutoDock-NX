#include <assert.h>
#include <stdio.h>
#include "../source/control.h"
// Deterministic simulation of auto-clear events around the IPC worker.
typedef int Thread;
typedef bool UEvent;
#define R_FAILED(rc) ((rc)!=0)
#define waiterForUEvent(e) (e)
static int launched, calls;
static bool stalled;
static void ueventCreate(UEvent *e,bool clear){assert(clear);*e=false;}
static void ueventSignal(UEvent *e){*e=true;}
static int threadCreate(Thread *t,void (*fn)(void*),void *a,void *b,int size,int priority,int core){
    (void)t;(void)fn;(void)a;(void)b;(void)size;(void)priority;(void)core;return 0;
}
static int threadStart(Thread *t){(void)t;launched++;return 0;}
static void threadClose(Thread *t){(void)t;}
static bool fetch_status(Status *s){(void)s;return false;}
static int waitSingle(UEvent *e,uint64_t timeout);
#include "../source/poll.h"
static int waitSingle(UEvent *e,uint64_t timeout){
    assert(e==&reply && timeout<=100000000);
    if(request && !stalled && timeout){
        request=false;calls++;
        result=(Status){.version=4,.state=0};
        available=true;
        ueventSignal(&reply);
    }
    if(!*e)return 1;
    *e=false;
    return 0;
}
int main(void){
    Status out={0};
    assert(status(&out) && calls==1);
    stalled=true;
    Filter f={0};
    for(int i=1;i<=60;i++){
        assert(!status(&out));
        assert(decide(&f,NULL,i*19200000ULL)==(i>=6?0:-1));
    }
    assert(launched==1 && calls==1);
    request=false;
    result=(Status){.version=4,.state=4,.active=1,.fps10=600};
    ueventSignal(&reply);
    stalled=false;
    assert(status(&out) && calls==2 && out.state==0);
    puts("PASS blocked poll, single worker, discarded late Docked reply");
}
