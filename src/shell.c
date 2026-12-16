#include "shell.h"

void fmt_u32(uint32_t v, char out[11])
{
    char tmp[10];
    int i = 0, j = 0;
    do { tmp[i++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (i) out[j++] = tmp[--i];
    out[j] = '\0';
}

void fmt_hex32(uint32_t v, char out[11])
{
    static const char digits[] = "0123456789ABCDEF";
    out[0] = '0';
    out[1] = 'x';
    for (int i = 0; i < 8; i++)
        out[2 + i] = digits[(v >> (28 - 4 * i)) & 0xF];
    out[10] = '\0';
}

/* Linked with -nostdlib, so no strcmp/strncmp: small string helpers below. */

bool parse_hex(const char *s, uint32_t *outhex)
{
    int count=0;
    uint32_t out=0;
    if (s[0] != '0' || (s[1] != 'x' && s[1] != 'X'))
    return false;
    s=s+2;
    while(*s!='\0'){
        uint32_t digit=0;
        if(*s>='0'&&*s<='9')digit=*s-'0';
        else if(*s>='a' && *s<='f')digit=*s-'a'+10;
        else if(*s>='A' && *s<='F')digit=*s-'A'+10;
        else{return false;}
        out=out<<4;
        out|=digit;
        s++;
        count++;
    }
    if(count==0 || count>8)return false;
    *outhex=out;
    return true;
}

bool str_eq(const char* src, const char* command){
    while(*src!='\0' && *src==*command){src++;command++;}
    return *src==*command;
}  

bool starts_with(const char* src, const char* prefix){
    while(*prefix!='\0' && *src==*prefix){src++;prefix++;}
    return *prefix=='\0'?1:0;
}

void shell_exec(const shell_io_t *io, const char *line)
{
    if(*line=='\0')return;
    if(str_eq(line,"help")){io->puts("commands: help, uptime, peek 0x<addr>\n");return;}
    else if(str_eq(line,"uptime")){
        io->puts("uptime: ");
        uint32_t uptime = io->uptime_s();
        char out[11];
        fmt_u32(uptime,out);
        io->puts(out);
        io->puts(" s\n");
        return;
    }
    else if(str_eq(line,"peek")){io->puts("usage: peek 0x<addr>\n");return;}
    else if(starts_with(line,"peek ")){
        line=line+5;
        uint32_t val=0;
        bool flag = parse_hex(line,&val);
        if(!flag){io->puts("usage: peek 0x<addr>\n");return;}
        else if((uintptr_t)val&3){io->puts("error: address must be 4-byte aligned\n");return;}
        char out[11];
        char out2[11];
        uint32_t regval=io->read32(val);
        fmt_hex32(regval,out2);
        fmt_hex32(val,out);
        io->puts(out);io->puts(": ");io->puts(out2);io->puts("\n");
        return;
    }
    else{io->puts("unknown command: ");io->puts(line);io->puts("\n");return;}
}
