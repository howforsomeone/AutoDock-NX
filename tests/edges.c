#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include "../source/control.h"
#include "../source/settings.h"
typedef uint64_t u64;
typedef unsigned Result;
typedef struct {uint32_t *p;} SharedMemory;
#define R_FAILED(rc) ((rc)!=0)
static jmp_buf done;
static int test,tick,tries,opens,closes;
static _Alignas(64) uint32_t a[1024],b[1024];
static uint32_t *live;
static void shmemClose(SharedMemory *sh){assert(sh->p);sh->p=NULL;closes++;}
static bool attach(SharedMemory *sh){
 assert(!sh->p);
 // Simulate replacement after a restore write but before readback.
 if(test==19 && tick==9 && live==a && a[80]==0x10100){
  memcpy(b,a,sizeof b);b[80]=0x10001;live=b;
 }
 sh->p=live;opens++;return true;
}
static uint32_t *shmemGetAddr(SharedMemory *sh){assert(sh->p);return sh->p;}
static void log_change(bool on,const char *what,u64 pid){(void)on;(void)what;(void)pid;}
static bool notify(int mode){assert(mode==1 || mode==0);++tries;return (test!=2 && test!=7 && test!=20) || tries>1;}
static void observe_screen(Screen *s,bool logging){(void)s;(void)logging;assert(0);}
static Result pmdmntGetApplicationProcessId(u64 *pid){*pid=11;return 0;}
static bool config_mock(Config *c){
 *c=(Config){.enabled=tick<8 || test==2 || test==3 || test==5 || test==6 || test==7 || (test>=9 && test!=16 && test!=19),.notifications=true};
 return !(test==18 && tick>=5 && tick%6==5);
}
#define load_config config_mock
static bool status(Status *s){
 *s=(Status){.version=4,.state=((test==3 && tick==8) || (test==6 && tick>=8))?8:4,.active=1,.fps10=600};
 if(test==9)return false;
 if(test==17 && tick>=8)s->state=0;
 if(test==18 && tick>=5)return false;
 if(test==20 && tick>=5 && tick<305)return tick%2==0;
 if(test==21 && tick>=5)return (tick-4)%6==0;
 if(test==22 && tick>=5 && (tick-4)%3)s->state=0;
 if(test==10)s->state=3;
 if(test==11)s->app_excluded=1;
 if(test==12 || test==13){s->app_excluded=1;if(test==12 || tick>=8)s->state=8;}
 if(test==2 && tick==5)return false;
 if(test==14){
  // Idle, two live samples, dropout, four live samples, then three idle.
  if(tick<=3 || tick>=11)s->state=0;
  if(tick==6)return false;
 }
 if(test==15 && tick%3==0)s->fps10=0;
 if(test==3 && tick>8)return false;
 return true;
}
static u64 armGetSystemTick(void){return (u64)tick*19200000;}
static void svcSleepThread(long long delay){
 assert(delay==1000000000LL);++tick;
 if(test==14){
  if(tick<=3)assert(a[80]==0x10100);
  else if(tick<=10)assert(a[80]==0x10000);
  else if(tick<=13)assert(a[80]==0x10001);
  else assert(a[80]==0x10000);
 }
 if(test==15)assert(a[80]==0x10100);
 if(test==2 && tick==9)assert(tries==1);
 if(test==2 && tick==10)assert(tries==1);
 if(test==11 && tick<=4)assert(a[80]==0x10100);
 if(test==11 && tick==5)assert(a[80]==0x10001);
 if((test==9 || test==10) && tick==7)assert(a[80]==0x10000);
 if((test==16 && tick==9) || (test==17 && tick==10)){
  memcpy(b,a,sizeof b);live=b;
 }
 if(test==19 && tick==10)assert(live==b && live[80]==0x10001);
 if(test==18 && tick==11)assert(live[80]==0x10000);
 if(tick==8 && test<14){
  if(test!=9 && test!=10 && test!=12)assert(a[80]==0x10001);
  if(test==1 || test==8 || test==13){memcpy(b,a,sizeof b);live=b;if(test==8)a[79]=0;}
  if(test==6 || test==3)a[79]=0;
  if(test==4)a[80]=0x10000;
 }
 if(tick==9 && (test==3 || test==6))a[79]=MAGIC;
 if(tick==(test==5 || test>=20?86401:100))longjmp(done,1);
}
#define sample_stream(s,on) ((on) && status(s))
#include "../source/loop.h"
int main(void){
 for(test=0;test<23;test++){
  memset(a,0,sizeof a);a[79]=MAGIC;a[80]=0x10100;
  live=a;tick=tries=opens=closes=0;
  if(!setjmp(done))run_loop();
  printf("case=%d tick=%d actual=%x old=%x notifications=%d opens=%d closes=%d\n",test,tick,live[80],a[80],tries,opens,closes);
  assert(opens-closes>=0 && opens-closes<=1);
  switch(test){
   case 0: case 1: case 8:assert(live[80]==0x10100 && opens==closes);break;
   case 2:assert(tries==1 && live[80]==0x10001);break;
   case 7:assert(tries==2 && live[80]==0x10001);break;
   case 15:assert(tries==0);break;
   case 16:case 19:assert(live[80]==0x10100 && opens==closes);break;
   case 20: case 21: case 22: case 5: case 11:assert(live[80]==0x10001 && tries==1);break;
   default:assert(live[80]==0x10000);break;
  }
  if(test==1 || test==13 || test==16 || test==17)assert(a[80]==0x10001);
 }
}
