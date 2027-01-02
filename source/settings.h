#pragma once
#include <errno.h>
#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#ifndef FILEBASE
#define FILEBASE "sdmc:/config/AutoDock/config.ini"
#endif
typedef struct { bool enabled,notifications,logging; } Config;
enum ConfigResult { CFG_OK, CFG_MISSING, CFG_INVALID, CFG_IO };
static inline enum ConfigResult parse_config(char *data,size_t n,Config *out) {
    if(!n || n>=1024 || memchr(data,0,n))return CFG_INVALID;
    data[n]=0;
    Config c={false,false,false};
    unsigned seen=0;
    for(char *line=data;line;){
        char *next=strchr(line,'\n');
        if(next)*next++=0;
        size_t len=strlen(line);
        if(len && line[len-1]=='\r')line[len-1]=0;
        if(strchr(line,'\r'))return CFG_INVALID;
        char *eq=strchr(line,'=');
        if(eq){
            *eq++=0;
            unsigned bit=!strcmp(line,"enabled")?1:!strcmp(line,"notifications")?2:!strcmp(line,"logging")?4:0;
            if(bit){
                if((seen&bit) || (strcmp(eq,"0") && strcmp(eq,"1")))return CFG_INVALID;
                seen|=bit;
                if(bit==1)c.enabled=*eq=='1';
                if(bit==2)c.notifications=*eq=='1';
                if(bit==4)c.logging=*eq=='1';
            }
        }
        line=next;
    }
    if(seen!=7)return CFG_INVALID;
    *out=c;
    return CFG_OK;
}
static inline enum ConfigResult read_once(const char *path, Config *out) {
    FILE *fp=fopen(path,"rb");
    if(!fp)return errno==ENOENT ? CFG_MISSING : CFG_IO;
    char data[1024];
    size_t n=fread(data,1,sizeof data,fp);
    bool io=ferror(fp)!=0;
    if(fclose(fp)!=0 || io)return CFG_IO;
    return parse_config(data,n,out);
}
// Require two matching negative results before considering the backup.
static inline enum ConfigResult inspect_config(const char *path,Config *out){
    enum ConfigResult first=read_once(path,out);
    if(first==CFG_OK)return first;
    enum ConfigResult second=read_once(path,out);
    if(second==CFG_OK)return second;
    return first==second ? second : CFG_IO;
}
static inline bool read_config_file(const char *path,Config *out){
    return inspect_config(path,out)==CFG_OK;
}
// A backup can predate an explicit disable. Restore preferences only.
static inline bool recovery_config(Config *out){
    if(!read_config_file(FILEBASE ".bak",out))return false;
    out->enabled=false;
    return true;
}
static inline bool load_config(Config *out) {
    enum ConfigResult r=inspect_config(FILEBASE,out);
    if(r==CFG_OK)return true;
    if(r==CFG_IO)return false;
    Config backup;
    if(!recovery_config(&backup))return false;
    r=inspect_config(FILEBASE,out);
    if(r==CFG_OK)return true;
    if(r==CFG_IO)return false;
    *out=backup;
    return true;
}
