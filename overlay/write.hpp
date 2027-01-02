// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "settings.hpp"
#define INIPATH "/config/AutoDock/config.ini"
struct WriteResult {
    const char *step;
    unsigned code;
};
inline WriteResult store_toggle(FsFileSystem *fs,bool Config::*key,bool desired){
    if(!fs)return {"Mount",1};
    FsFile file{};
    Result rc=fsFsOpenFile(fs,INIPATH,FsOpenMode_Read|FsOpenMode_Write,&file);
    if(rc)return {"Open",rc};
    struct Guard { FsFile *f; ~Guard(){fsFileClose(f);} } guard{&file};
    s64 size=0;
    rc=fsFileGetSize(&file,&size);
    if(rc)return {"Size",rc};
    char data[1024];
    if(size<1 || size>=(s64)sizeof data)return {"INI size",1};
    u64 count=0;
    rc=fsFileRead(&file,0,data,size,0,&count);
    if(rc || count!=(u64)size)return {"Read",rc?rc:1u};
    data[size]=0;
    const char *name=key==&Config::enabled?"enabled=":"notifications=";
    size_t len=strlen(name);
    int pos=-1;
    for(int i=0;i<size;i++){
        if(i && data[i-1]!='\n')continue;
        if(i+(s64)len>=size || memcmp(data+i,name,len))continue;
        if(pos!=-1)return {"Duplicate",1};
        pos=i+len;
        if((data[pos]!='0' && data[pos]!='1') || !strchr("\r\n",data[pos+1]))return {"Format",1};
    }
    if(pos<0)return {"Missing key",1};
    char value=desired?'1':'0';
    if(data[pos]==value)return {nullptr,0};
    // Keep the primary file continuously available to the background reader.
    FsFile backup{};
    rc=fsFsOpenFile(fs,INIPATH ".bak",FsOpenMode_Write,&backup);
    if(rc==0x202){
        rc=fsFsCreateFile(fs,INIPATH ".bak",size,0);
        if(!rc)rc=fsFsOpenFile(fs,INIPATH ".bak",FsOpenMode_Write,&backup);
    }
    if(rc)return {"Backup",rc};
    rc=fsFileSetSize(&backup,size);
    if(!rc)rc=fsFileWrite(&backup,0,data,size,FsWriteOption_Flush);
    fsFileClose(&backup);
    if(rc)return {"Backup write",rc};
    rc=fsFileWrite(&file,pos,&value,1,FsWriteOption_Flush);
    if(rc)return {"Write",rc};
    char check=0;
    rc=fsFileRead(&file,pos,&check,1,0,&count);
    if(rc || count!=1 || check!=value)return {"Verify",rc?rc:1u};
    return {nullptr,0};
}

inline WriteResult read_native(FsFileSystem *fs,Config *out){
    FsFile f{};
    Result r=fsFsOpenFile(fs,INIPATH,FsOpenMode_Read,&f);
    if(r)return {"Open INI",r};
    char data[1024];
    u64 n=0;
    r=fsFileRead(&f,0,data,sizeof(data),0,&n);
    fsFileClose(&f);
    if(r)return {"Read INI",r};
    if(parse_config(data,n,out)!=CFG_OK)return {"INI format",1};
    return {nullptr,0};
}
