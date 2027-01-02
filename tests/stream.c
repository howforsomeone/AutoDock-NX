#include "../source/control.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static unsigned rng=123456;
static unsigned rnd(void){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;return rng;}
int main(void){
    uint32_t raw[16]={4,4,1,1920,1080,600,600};
    Status s;
    Filter f={0};
    int y=-1;
    for(int i=0;i<4;i++){memcpy(&s,raw,64);y=decide(&f,&s,i*19200000ULL);}
    printf("60fps after 3 seconds: %d (expected 1)\n",y);
    int bad=y!=1;
    raw[6]=0;raw[14]=1;f=(Filter){0};
    for(int i=0;i<4;i++){memcpy(&s,raw,64);y=decide(&f,&s,i*19200000ULL);}
    printf("active stream with excluded app: %d (expected 1)\n",y);
    bad+=y!=1;
    s.state=8;
    for(int i=1;i<=12;i++)assert(decide(&f,&s,i*19200000ULL)==(i<3?-1:0));
    unsigned errors=0,changes=0;
    int applied=0;
    for(int k=0;k<1000000;k++){
        f=(Filter){0};
        int mode=rnd()&1;
        raw[1]=mode?4:0;raw[14]=k&1;
        raw[5]=mode?(rnd()%2400+1):0;
        raw[6]=rnd()%2401;
        raw[15]=rnd();
        memcpy(&s,raw,64);
        for(int i=1;i<=7;i++){
            y=decide(&f,&s,i*19200000ULL);
            errors+=y!=(i<(mode?4:3)?-1:mode);
            if(y>=0 && y!=applied){changes++;applied=y;}
        }
    }
    printf("7M simulated samples, decision mismatches=%u, transitions=%u\n",errors,changes);
    _Alignas(8) uint32_t page[1024]={0};
    for(int k=0;k<50000;k++){
        Override saved={0};
        int i=rnd()%1022;
        page[i]=MAGIC;page[i+1]=0x10000;
        assert(update_mode(page,i,1,&saved,false));
        page[i+1]=0xffffffff;
        assert(!update_mode(page,i,0,&saved,false));
        page[i]=page[i+1]=0;
    }
    puts("50000 valid + 50000 invalid shared records PASS");
    return bad||errors;
}
