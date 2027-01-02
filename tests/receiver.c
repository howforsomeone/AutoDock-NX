#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source/control.h"
#include "../source/view.h"
typedef unsigned Handle;
typedef uint64_t u64;
typedef uint32_t u32;
typedef int32_t s32;
typedef struct { u32 words[2]; } HipcHeader;
typedef struct {
 struct {u32 type,num_data_words,send_pid,num_copy_handles,num_move_handles,
             num_send_statics,num_send_buffers,num_recv_buffers,num_exch_buffers;} meta;
 struct {Handle *copy_handles,*move_handles;void *data_words;} data;
 u64 pid;
} HipcParsedRequest;
#define INVALID_HANDLE 0
#define R_FAILED(rc) ((rc)!=0)
#define R_SUCCEEDED(rc) ((rc)==0)
#define smEncodeName(x) (x)
static u64 now=1;
static bool incoming,ready;
static int handles;
static HipcHeader tls;
static HipcParsedRequest msg;
static u64 armGetSystemTick(void){return now;}
static int smRegisterService(Handle *p,const char*n,bool light,int max){
 assert(!strcmp(n,VIEW_SERVICE)&&!light&&max==1);
 *p=1;handles++;return 0;
}
static void smUnregisterService(const char*n){assert(!strcmp(n,VIEW_SERVICE));}
static void svcCloseHandle(Handle h){assert(h&&handles>0);handles--;}
static int waitSingleHandle(Handle h,u64 timeout){assert(!timeout);return !(h==1?incoming:ready);}
static int svcAcceptSession(Handle *p,Handle h){assert(h==1);*p=2;handles++;incoming=false;return 0;}
static void *armGetTls(void){return &tls;}
static int svcReplyAndReceive(s32 *idx,Handle *h,int n,Handle target,u64 timeout){
 assert(*h==2 && n==1 && !target && !timeout);*idx=0;return 0;
}
static HipcParsedRequest hipcParseRequest(void *buf){assert(buf==&tls);return msg;}
static int pmdmntGetProcessId(u64 *pid,u64 id){assert(id==0x4200000041444E58ULL);*pid=42;return 0;}
#include "../overlay/receiver.h"
int main(void){
 open_view();
 for(int i=0;i<10000;i++)pump_view();
 assert(handles==1 && !last_view.tick);
 incoming=true;pump_view();assert(handles==2);
 now+=1920000;pump_view();assert(handles==1);
 Status s={.version=4,.state=4,.active=1,.fps10=600,.app_excluded=1};
 StreamView v=make_view(&s,now);
 assert(v.stream==1 && v.fps==600);
 msg.meta.type=VIEW_KIND;msg.meta.num_data_words=4;msg.meta.send_pid=1;
 msg.data.data_words=&v;msg.pid=43;
 ready=incoming=true;pump_view();assert(!last_view.tick);
 msg.pid=42;incoming=true;pump_view();assert(current_view(&last_view,now));
 now+=38400000;assert(!current_view(&last_view,now));
 for(int i=0;i<10000;i++){
    v=make_view(i%2?&s:NULL,++now);
    incoming=true;pump_view();
    assert(last_view.stream==(i%2?1:-1) && handles==1);
 }
 incoming=true;ready=false;pump_view();close_view();
 assert(!handles && !last_view.tick);
 puts("PASS overlay nonblocking reads, timeout, PID, stale data and shutdown");
}
