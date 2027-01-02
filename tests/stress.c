#include <stdio.h>
#include "control.h"

static bool write_docked(uint32_t *page,int i){
#ifdef BASELINE
    return apply_mode(page,i,1);
#else
    Override saved={0};
    return update_mode(page,i,1,&saved,false);
#endif
}

int main(void){
    _Alignas(64) uint32_t page[1024]={0};
    unsigned failures[2]={0},corrupt=0;
    for(unsigned k=0;k<20000000;k++){
        int i=k%1022;
        page[i]=MAGIC;
        page[i+1]=0x10100;
        bool ok=write_docked(page,i);
        if(!ok)failures[i&1]++;
        if(page[i]!=MAGIC || page[i+1]!=(ok?0x10001u:0x10100u))corrupt++;
        page[i]=page[i+1]=0;
    }
    printf("ARM attempts=20000000 aligned_fail=%u unaligned_fail=%u corrupt=%u\n",
           failures[0],failures[1],corrupt);
    return failures[0] || failures[1] || corrupt;
}
