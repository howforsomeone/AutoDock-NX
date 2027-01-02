#include <assert.h>
#include <stdio.h>
#include "control.h"

// Same million samples for both builds. Check exact timing against each
// policy and compare the resulting modes once both have reached consensus.
int main(void){
    Filter filter={0};
    unsigned seed=2027;
    int mode=-1,live=0,idle=0,absent=0;
    bool managed=false;
    for(unsigned step=0;step<1000000;step++){
        if(step%137==0){
            filter=(Filter){0};
            mode=-1;
            live=idle=absent=0;
            managed=false;
        }
        if(step%79==0){
            Notice notice={.last=mode+1};
            resume_filter(&filter,&notice,true);
            managed=managed && mode==1;
            live=idle=absent=0;
        }
        if(step%11==0)seed=1664525u*seed+1013904223u;
        Status s={.version=4,.active=1,.state=4,.fps10=600};
        unsigned phase=seed%6;
        if(phase==1)s.state=0;
        if(phase==2)s.fps10=0;
        if(phase==3)s.state=2;
        if(phase==4)s.fps10=2400;
        bool outage=phase==5;
        bool streaming=phase==0 || phase==4;
        live=streaming?live+1:0;
        idle=!outage && !streaming?idle+1:0;
#ifdef BASELINE
        absent=outage && managed?absent+1:0;
        const int threshold=5;
#else
        absent=streaming?0:absent+1;
        const int threshold=4;
#endif
        int expected=live>=threshold?1:idle>=3 || absent>=6?0:-1;
#ifdef BASELINE
        int next=decide(&filter,outage?NULL:&s);
#else
        int next=decide(&filter,outage?NULL:&s,step*19200000ULL);
#endif
        assert(next==expected);
        if(next>=0){
            managed=filter.managed=true;
            mode=next;
        }
        if(live>=5 || idle>=3)assert(putchar('0'+mode)!=EOF);
    }
    return ferror(stdout);
}
