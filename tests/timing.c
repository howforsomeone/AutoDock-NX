#include <assert.h>
#include <stdio.h>
#include "../source/control.h"
int main(void){
 Status live={.version=4,.state=4,.active=1,.fps10=600};
 Status idle={.version=4,.state=8,.active=1,.fps10=600,.app_excluded=1};
 Status waiting={.version=4,.state=3,.active=1};
 const Status *in[]={&live,&idle,&waiting,NULL};
 unsigned switches=0;
 for(unsigned seq=0;seq<(1u<<20);seq++){
   Filter f={0};
   int n=0,m=0,silence=0;
   for(int i=0;i<10;i++){
      unsigned v=(seq>>(2*i))&3;
      live.app_excluded=i&1;
      n=v==0?n+1:0;m=v==1?m+1:0;silence=v?silence+1:0;
      int got=decide(&f,in[v],i*19200000ULL);
      assert(got==(n>=4?1:m>=3||silence>=6?0:-1));
      if(got==1 && n==4)switches++;
   }
 }
 printf("PASS 1048576 sequences, 10485760 decisions, %u confirmed starts\n",switches);
 Filter boundary={0};
 assert(decide(&boundary,&live,0)==-1);
 assert(decide(&boundary,&live,19200000)==-1);
 assert(decide(&boundary,&live,57599999)==-1);
 assert(decide(&boundary,&live,57600000)==1);
 for(int width=1000;width<=4000;width+=500){
   int accepted=0;
   for(int start=0;start<1000;start++){
      Filter f={0};
      for(int t=0;t<5000;t+=1000){
        int y=decide(&f,t>=start && t<start+width ? &live:&idle,t*19200ULL);
        if(y==1){accepted++;break;}
      }
   }
   assert(accepted==(width<=3000?0:width-3000));
   printf("pulse %d ms: %d/1000 phases triggered Docked\n",width,accepted);
 }
}
