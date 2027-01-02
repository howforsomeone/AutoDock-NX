#include <assert.h>
#include <stdio.h>
#include "control.h"

// Run identical normal stream and outage traces against both release headers.
// At startup 0.5.6 ignores outages. Compare outages only after a
// confirmed session, and test the new startup policy in check.c.
int main(void){
    Filter filter={0};
    Notice notice={0};
    unsigned seed=2027;
    int mode=-1;
    for(unsigned step=0;step<1000000;step++){
        if(step%137==0){filter=(Filter){0}; notice=(Notice){0}; mode=-1;}
        if(step%79==0)resume_filter(&filter,&notice,true);
        if(step%11==0)seed=1664525u*seed+1013904223u;
        Status s={.version=4,.active=1,.state=4,.fps10=600};
        unsigned phase=seed%6;
        if(phase==1)s.state=0;
        if(phase==2)s.fps10=0;
        if(phase==3)s.state=2;
        if(phase==4)s.fps10=2400;
        bool outage=phase==5 && step%11>=5 && filter.managed;
        int next=decide(&filter,outage?NULL:&s);
        if(next>=0){
            filter.managed=true;
            mode=next;
            queue_mode(&notice,mode,(seed&16)!=0);
        }
        assert(putchar((next+1)|((mode+1)<<2)|(notice.tries<<4))!=EOF);
        if(notice.tries)sent(&notice,step%3==0);
    }
    return ferror(stdout);
}
