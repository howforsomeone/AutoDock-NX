#include <assert.h>
#include <stdio.h>
#include "../source/control.h"
static int poll_once(Filter *f,const Status *s){
    static uint64_t clock;
    return decide(f,s,clock+=19200000);
}
int main(void) {
    for(int same=0;same<=1;same++) for(int last=0;last<=2;last++) {
        Filter before={.managed=true,.lost=5,.count=4};
        Notice pending={.last=last,.tries=2};
        resume_filter(&before,&pending,same);
        assert(!pending.tries && !before.count && !before.lost);
        for(int i=1;i<=6;i++)
            assert(poll_once(&before,NULL)==((i==6)?0:-1));
    }
    puts("PASS resume and six missing samples");
    int cases=0;
    uint32_t fps[]={0,1,600,2400,2401,UINT32_MAX};
    for(unsigned state=0;state<=10;++state)
    for(unsigned active=0;active<2;++active)
    for(unsigned excluded=0;excluded<2;excluded++)
    for(unsigned flags=0;flags<64;++flags)
    for(int i=0;i<6;++i) {
        Status s={.version=3,.active=active,.flags=flags,.state=state,.fps10=fps[i]};
        Filter f={0};
        s.app_excluded=excluded;
        bool live=state==4 && active && i>=1 && i<=3;
        bool uncertain=state>=9 || (active && (state==3 || (state==2 && (flags&4))));
        int delay=live?4:uncertain?6:3;
        for(int j=1;j<=7;++j)
            assert(poll_once(&f,&s)==(j>=delay?(int)live:-1));
        ++cases;
    }
    Status s={.version=3,.state=4,.active=1,.fps10=600};
    Filter f={0};
    for(int i=0;i<3;i++) assert(poll_once(&f,&s)==-1);
    assert(poll_once(&f,NULL)==-1);
    for(int i=0;i<3;i++) assert(poll_once(&f,&s)==-1);
    assert(poll_once(&f,&s)==1);
    f.managed=true;
    for(int i=0;i<5;i++) assert(poll_once(&f,NULL)==-1);
    assert(poll_once(&f,NULL)==0);
    _Alignas(8) uint32_t p[1024]={0};
    assert(locate(p)==-1);
    Override saved={0};
    for(int i=0;i<1022;i++) {
        p[i]=MAGIC; p[i+1]=0x10100;
        assert(locate(p)==i);
        // Includes the 4-byte aligned SaltyNX layout at byte offset 316.
        assert(update_mode(p,i,1,&saved,false) && p[i+1]==0x10001);
        assert(update_mode(p,i,0,&saved,false) && p[i+1]==0x10000);
        assert(update_mode(p,i,0,&saved,true) && p[i+1]==0x10100 && !saved.owned);
        assert(update_mode(p,i,1,&saved,false));
        p[i+1]=0x10000;
        assert(update_mode(p,i,0,&saved,true) && p[i+1]==0x10000 && !saved.owned);
        p[i+1]=0;
        assert(!update_mode(p,i,1,&saved,false));
        p[i]=0;
    }
    p[1023]=MAGIC;
    assert(locate(p)==-1);
    p[0]=MAGIC;p[1]=0x10000;
    assert(locate(p)==-1);
    f=(Filter){.managed=true};
    s.state=3;
    for(int j=1;j<=6;j++)assert(poll_once(&f,&s)==(j==6?0:-1));
    s.state=8;
    assert(sample_target(&s)==0 && poll_once(&f,&s)==0);
    f=(Filter){0};
    for(int j=1;j<=6;j++)assert(poll_once(&f,j%2?&s:NULL)==(j==6?0:-1));
    Screen screen={0};
    assert(changed(&screen,1280,720));
    assert(!changed(&screen,1280,720));
    assert(!changed(&screen,0,0));
    assert(changed(&screen,1920,1080));
    Notice idle={0};
    observe_idle(&idle,1,true); assert(!idle.tries);
    observe_idle(&idle,0,true); assert(idle.tries==3 && idle.pending==0);
    Notice first={0};
    queue_mode(&first,1,true); assert(first.tries==3 && first.pending==1);
    sent(&first,true); queue_mode(&first,1,true); assert(!first.tries);
    first=(Notice){0};
    queue_mode(&first,1,false); assert(!first.tries);
    puts("PASS: first Docked, idle transitions, screen resolution");
    Notice n={0};
    queue_mode(&n,0,true); assert(!n.tries);
    queue_mode(&n,1,true); assert(n.tries==3 && n.pending==1);
    sent(&n,false); sent(&n,false); assert(n.tries==1);
    sent(&n,true); queue_mode(&n,1,true); assert(!n.tries);
    queue_mode(&n,0,false); assert(!n.tries);
    puts("PASS: filter, missing status, shared page, notification retries");
    printf("%d status combinations and 1022 positions\n",cases);
}
