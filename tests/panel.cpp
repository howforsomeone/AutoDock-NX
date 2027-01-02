#include <string>
#include <cassert>
#include <cstdio>
#include <cstring>
using Result=unsigned;using s64=long long;using u64=unsigned long long;
struct FsFileSystem {};
struct FsFile {std::string *s;};
enum {FsOpenMode_Read=1,FsOpenMode_Write=2,FsWriteOption_Flush=1};
std::string ini,backup;
bool exists=false;
int fail=0,handles=0;
Result fsFsOpenFile(FsFileSystem*,const char *p,int,FsFile *f){
 bool bak=strstr(p,".bak");
 if(bak&&!exists)return 0x202;
 if(fail==1)return 5;
 f->s=bak?&backup:&ini;handles++;return 0;
}
void fsFileClose(FsFile*){handles--;}
Result fsFileGetSize(FsFile*f,s64*n){*n=f->s->size();return 0;}
Result fsFileRead(FsFile*f,s64 pos,char*v,s64 n,int,u64*got){
 if(fail==5 && n==1024)return 5; if(fail==2)return 5;
 *got=f->s->copy(v,n,pos);return 0;
}
Result fsFsCreateFile(FsFileSystem*,const char*,s64 n,int){exists=true;backup.resize(n);return 0;}
Result fsFileSetSize(FsFile*f,s64 n){f->s->resize(n);return 0;}
Result fsFileWrite(FsFile*f,s64 pos,char*v,s64 n,int){
 if((fail==3&&f->s==&backup)||(fail==4&&f->s==&ini))return 5;
 f->s->replace(pos,n,v,n);if(fail==6&&f->s==&ini)fail=5;return 0;
}
#include "../overlay/write.hpp"
#include <functional>
#include <vector>
int live=0;
void svcSleepThread(long){}
u64 armGetSystemTick(){static u64 t;return t+=19200000;}
extern "C" int autodock_running(){return live;}
extern "C" void pump_view(){}
extern "C" void probe(int*m,int*s,int*f){*m=-3;*s=live;*f=live?599:0;}
namespace tsl{
namespace hlp{template<class F> void doWithSmSession(F f){f();}}
namespace elm{
struct Element{virtual ~Element()=default;};
struct ListItem:Element{std::string v;ListItem(const char*,const char*x=""):v(x){}void setValue(std::string a,bool=false){v=a;}};
struct ToggleListItem:ListItem{bool b;std::function<void(bool)> cb;ToggleListItem(const char*l,bool a):ListItem(l),b(a){}void setState(bool a){b=a;}void setStateChangedListener(std::function<void(bool)> f){cb=f;}void press(){b=!b;cb(b);}};
struct CategoryHeader:Element{CategoryHeader(const char*){}};
struct List:Element{std::vector<Element*> items;void addItem(Element*x){items.push_back(x);}~List(){for(auto x:items)delete x;}};
struct OverlayFrame:Element{List *list;OverlayFrame(const char*,const char*){}void setContent(List*x){list=x;}~OverlayFrame(){delete list;}};
}
struct Gui{virtual elm::Element* createUI()=0;virtual void update()=0;};
}
bool noThread=false;
struct Thread {void (*run)(void*);};
Result threadCreate(Thread*t,void(*fn)(void*),void*,void*,int,int,int){t->run=fn;return noThread?1:0;}
Result threadStart(Thread*t){t->run(nullptr);return 0;}
void threadWaitForExit(Thread*){}
void threadClose(Thread*){}
#include "../overlay/panel.hpp"
int main(){
 ini="[AutoDock]\nenabled=0\nlogging=1\nnotifications=0\n";
 Panel panel;
 auto frame=(OverlayFrame*)panel.createUI();auto &items=frame->list->items;
 auto field=[&](int i){return ((ListItem*)items[i])->v;};
 for(int i=0;i<20000;i++){
  noThread=i%5==0;
  live=i/10000;panel.update();
  assert(field(5)==(live?"Active":"Idle")&&field(8)=="Attach failed");
  assert(field(9)==(live?"Running":"Not detected"));
  if(live)assert(field(6)=="59.9");
  auto button=(ToggleListItem*)items[i%2];button->press();assert(field(2)=="Saving...");panel.update();
  Settings check;assert(!read_native(&sd,&check).code);
  assert(field(2)=="Saved" && (i%2?check.notifications:check.enabled)==button->b && !handles);
 }
 puts("PASS 10000 idle + 10000 active 59.9 fps, NXRT unavailable, mock buttons");

 for(int i=0;i<2;i++){
    auto button=(ToggleListItem*)items[i];
    bool before=button->b;
    fail=6;button->press();assert(field(2)=="Saving...");panel.update();
    assert(field(2)=="Checking..." && button->b!=before);
    for(int j=0;j<60;j++)panel.update();
    assert(button->b!=before);
    fail=0;panel.update();
    Settings check;assert(!read_native(&sd,&check).code);
    assert(field(2)=="Synced" && button->b==(i?check.notifications:check.enabled));
    auto original=ini;
    fail=4;button->press();assert(field(2)=="Saving...");panel.update();
    assert(ini==original && button->b!=before && field(2)!="Saved" && !handles);
    fail=0;
 }
 ini="[AutoDock]\nenabled=0\nlogging=1\nnotifications=0\n";
 panel.update();
 assert(!((ToggleListItem*)items[0])->b && !((ToggleListItem*)items[1])->b && !handles);
 delete frame;
 puts("PASS read recovery, failed writes, external changes");
}
