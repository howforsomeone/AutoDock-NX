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
 if(fail==2)return 5;
 *got=f->s->copy(v,n,pos);return 0;
}
Result fsFsCreateFile(FsFileSystem*,const char*,s64 n,int){exists=true;backup.resize(n);return 0;}
Result fsFileSetSize(FsFile*f,s64 n){f->s->resize(n);return 0;}
Result fsFileWrite(FsFile*f,s64 pos,char*v,s64 n,int){
 if((fail==3&&f->s==&backup)||(fail==4&&f->s==&ini))return 5;
 f->s->replace(pos,n,v,n);return 0;
}
#include "../overlay/write.hpp"
int main(){
 FsFileSystem fs;
 for(auto eol:{"\n","\r\n"}){
  ini=std::string("[AutoDock]")+eol+"enabled=1"+eol+"logging=1"+eol+"notifications=1"+eol;
  for(int i=0;i<5000;i++){
   auto before=ini;
   auto key=i%2?&Config::notifications:&Config::enabled;
   auto pos=ini.find(i%2?"notifications=":"enabled=")+(i%2?14:8);
   auto target=before;
   target[pos]=i%4>=2?'1':'0';
   assert(!store_toggle(&fs,key,i%4>=2).code);
   Config result{};assert(!read_native(&fs,&result).code && result.*key==(i%4>=2) && result.logging);
   assert(backup==before && ini==target && !handles);
  }
  for(fail=1;fail<=4;fail++){
   auto before=ini;
   assert(store_toggle(&fs,&Config::enabled,false).code);
   assert(ini==before&&!handles);
  }
  fail=0;
 }
 puts("PASS 10000 switches, LF/CRLF, 8 simulated failures");
}
