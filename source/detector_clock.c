/* Explicit one-shot UTC setting; no firmware/debug/disk/admin operations.
 * Build with src/carrier/sha256.c; Windows: -lsetupapi -lcfgmgr32.
 * SET is sent at most once. Wait for exact-device permission readiness before
 * opening; only failed opens with no handle may be retried. FINISH releases
 * serial while retaining file access on H7 firmware.
 */
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <ctype.h>
#include "sha256.h"
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <setupapi.h>
#include <cfgmgr32.h>
#include <conio.h>
static HANDLE port=INVALID_HANDLE_VALUE;
static const GUID ports_guid={0x4d36e978,0xe325,0x11ce,{0xbf,0xc1,0x08,0x00,0x2b,0xe1,0x03,0x18}};
static const GUID comport_guid={0x86e0d1e0,0x8089,0x11d0,{0x9c,0xe4,0x08,0x00,0x3e,0x30,0x1f,0x73}};
/* DEVPKEY_Device_BusReportedDeviceDesc, Devpkey.h: USB product name. */
static const DEVPROPKEY product_key={{0x540b947e,0x8b40,0x45bc,{0xa8,0xa2,0x6a,0x0b,0x89,0x4c,0xbd,0xa2}},4};
static double monotonic(void){return GetTickCount64()/1000.0;}
static void pause_ms(unsigned n){Sleep(n);}
static double utc_now(void){FILETIME ft;ULARGE_INTEGER n;GetSystemTimePreciseAsFileTime(&ft);n.LowPart=ft.dwLowDateTime;n.HighPart=ft.dwHighDateTime;return (n.QuadPart-116444736000000000ULL)/10000000.0;}
#else
#include <unistd.h>
#include <fcntl.h>
#include <dirent.h>
#include <termios.h>
#include <sys/ioctl.h>
#include <sys/file.h>
#include <errno.h>
#include "detector_serial_access.h"
static int port=-1;
static double now(clockid_t id){struct timespec t;if(clock_gettime(id,&t))return -1;return t.tv_sec+t.tv_nsec/1e9;}
static double monotonic(void){return now(CLOCK_MONOTONIC);}
static double utc_now(void){return now(CLOCK_REALTIME);}
static void pause_ms(unsigned n){struct timespec t={n/1000,(long)(n%1000)*1000000};while(nanosleep(&t,&t)&&errno==EINTR){}}
#endif
static char uid[25],selected_uid[25],port_name[256];
static int verbose,open_retryable,open_error;
struct device_choice { char uid[25],port[256],label[128]; };
static struct device_choice choices[16];
static unsigned choice_count;
static const char *device_name="Detector";
static int interactive(void){
#ifdef _WIN32
    DWORD input,output;return GetConsoleMode(GetStdHandle(STD_INPUT_HANDLE),&input)&&GetConsoleMode(GetStdHandle(STD_OUTPUT_HANDLE),&output);
#else
    return isatty(STDIN_FILENO)&&isatty(STDOUT_FILENO);
#endif
}
static void final_key(void){
    if(!interactive())return;
    puts("Press any key to continue");fflush(stdout);
#ifdef _WIN32
    int c=_getch();if(c==0||c==224)(void)_getch();
#else
    struct termios saved,raw;if(tcgetattr(STDIN_FILENO,&saved))return;
    raw=saved;raw.c_lflag&=~(ICANON|ECHO|ISIG|IEXTEN);raw.c_cc[VMIN]=1;raw.c_cc[VTIME]=0;
    if(tcsetattr(STDIN_FILENO,TCSANOW,&raw))return;
    unsigned char c;while(read(STDIN_FILENO,&c,1)<0&&errno==EINTR){}
    (void)tcsetattr(STDIN_FILENO,TCSANOW,&saved);
#endif
    putchar('\n');
}
static int hex_valid(const char *s,unsigned bytes){if(strlen(s)!=bytes)return 0;for(unsigned n=0;n<bytes;n++)if(!isxdigit((unsigned char)s[n]))return 0;return 1;}
static int uid_valid(const char *s){return hex_valid(s,24);}
static void upper(char *s){for(;*s;s++)*s=(char)toupper((unsigned char)*s);}
static int candidate(const char *id,const char *name,const char *label){
    char tmp[25];if(!uid_valid(id))return 0;memcpy(tmp,id,25);upper(tmp);
    if(selected_uid[0]&&strcmp(tmp,selected_uid))return 0;
    if(choice_count<sizeof choices/sizeof choices[0]){
        struct device_choice *c=&choices[choice_count++];memcpy(c->uid,tmp,25);
        snprintf(c->port,sizeof c->port,"%s",name);snprintf(c->label,sizeof c->label,"%s",label);
        for(char *q=c->label;*q;q++)if((unsigned char)*q<32||(unsigned char)*q>=127)*q='?';
    }else return 1; /* count still exposes overflow; selection refuses it */
    memcpy(uid,tmp,25);snprintf(port_name,sizeof port_name,"%s",name);return 1;
}
#ifdef _WIN32
static int discover(void){
    choice_count=0;int count=0;HDEVINFO set=SetupDiGetClassDevsA(&ports_guid,0,0,DIGCF_PRESENT);
    if(set==INVALID_HANDLE_VALUE)return -1;
    SP_DEVINFO_DATA info={.cbSize=sizeof info};
    for(DWORD n=0;SetupDiEnumDeviceInfo(set,n,&info);n++){
        char id[512],instance[512],name[64];DEVINST node=info.DevInst;ULONG status,problem;int exact=0;
        if(CM_Get_DevNode_Status(&status,&problem,node,0)!=CR_SUCCESS||problem||!(status&DN_STARTED))continue;
        if(CM_Get_Device_IDA(node,id,sizeof id,0)!=CR_SUCCESS)continue;
        upper(id);if(strncmp(id,"USB\\VID_1209&PID_0001&MI_00\\",28))continue;
        strcpy(instance,id);
        for(unsigned p=0;p<3;p++){
            DEVINST parent;if(CM_Get_Parent(&parent,node,0)!=CR_SUCCESS)break;node=parent;
            if(CM_Get_Device_IDA(node,id,sizeof id,0)!=CR_SUCCESS)break;upper(id);
            const char prefix[]="USB\\VID_1209&PID_0001\\";
            if(!strncmp(id,prefix,sizeof prefix-1)&&uid_valid(id+sizeof prefix-1)){exact=1;break;}
        }
        if(!exact)continue;
        /* DN_STARTED can precede the enabled COM interface during USB return.
         * Match the existing engineering tool's PRESENT interface readiness;
         * never probe readiness by repeatedly opening the serial device. */
        ULONG chars=0;char links[4096];
        if(CM_Get_Device_Interface_List_SizeA(&chars,(LPGUID)&comport_guid,instance,CM_GET_DEVICE_INTERFACE_LIST_PRESENT)!=CR_SUCCESS||chars<2||chars>sizeof links)continue;
        memset(links,0,sizeof links);
        if(CM_Get_Device_Interface_ListA((LPGUID)&comport_guid,instance,links,chars,CM_GET_DEVICE_INTERFACE_LIST_PRESENT)!=CR_SUCCESS||!links[0])continue;
        size_t first=strnlen(links,chars);
        if(first+1>=chars||links[first+1])continue;
        if(CM_Get_DevNode_Status(&status,&problem,info.DevInst,0)!=CR_SUCCESS||problem||!(status&DN_STARTED))continue;
        HKEY key=SetupDiOpenDevRegKey(set,&info,DICS_FLAG_GLOBAL,0,DIREG_DEV,KEY_QUERY_VALUE);
        if(key==INVALID_HANDLE_VALUE)continue;DWORD type=0,size=sizeof name;
        LONG rc=RegQueryValueExA(key,"PortName",0,&type,(BYTE *)name,&size);RegCloseKey(key);
        if(rc||type!=REG_SZ||size<5||size>=sizeof name||name[size-1]||strncmp(name,"COM",3))continue;
        for(char *q=name+3;*q;q++)if(!isdigit((unsigned char)*q)){name[0]=0;break;}
        if(name[0]){
            char label[128]="Compatible detector";WCHAR product[128];DEVPROPTYPE type=0;ULONG bytes=sizeof product;
            if(CM_Get_DevNode_PropertyW(node,&product_key,&type,(PBYTE)product,&bytes,0)==CR_SUCCESS&&
               type==DEVPROP_TYPE_STRING&&bytes>=sizeof(WCHAR)&&bytes<=sizeof product&&bytes%sizeof(WCHAR)==0&&product[bytes/sizeof(WCHAR)-1]==0){
                if(!WideCharToMultiByte(CP_UTF8,0,product,-1,label,sizeof label,0,0))strcpy(label,"Compatible detector");
            }
            count+=candidate(strrchr(id,'\\')+1,name,label);
        }
    }
    SetupDiDestroyDeviceInfoList(set);return count;
}
static int open_port(void){
    open_retryable=0;
    char path[280];snprintf(path,sizeof path,"\\\\.\\%s",port_name);
    port=CreateFileA(path,GENERIC_READ|GENERIC_WRITE,0,0,OPEN_EXISTING,0,0);
    if(port==INVALID_HANDLE_VALUE){open_error=(int)GetLastError();open_retryable=open_error==ERROR_ACCESS_DENIED||open_error==ERROR_FILE_NOT_FOUND;return 0;}
    DCB dcb={.DCBlength=sizeof dcb};if(!GetCommState(port,&dcb))return 0;
    dcb.BaudRate=115200;dcb.ByteSize=8;dcb.Parity=NOPARITY;dcb.StopBits=ONESTOPBIT;
    dcb.fBinary=1;dcb.fOutxCtsFlow=0;dcb.fOutxDsrFlow=0;dcb.fDsrSensitivity=0;
    dcb.fDtrControl=DTR_CONTROL_ENABLE;dcb.fRtsControl=RTS_CONTROL_DISABLE;dcb.fInX=dcb.fOutX=0;
    COMMTIMEOUTS t={.ReadIntervalTimeout=MAXDWORD,.ReadTotalTimeoutConstant=100,.WriteTotalTimeoutConstant=1000};
    return SetCommState(port,&dcb)&&SetCommTimeouts(port,&t)&&EscapeCommFunction(port,SETDTR);
}
static int close_port(void){int ok=1;if(port!=INVALID_HANDLE_VALUE){ok=EscapeCommFunction(port,CLRDTR)!=0;if(!CloseHandle(port))ok=0;port=INVALID_HANDLE_VALUE;}return ok;}
static int port_open(void){return port!=INVALID_HANDLE_VALUE;}
static int permission_ready(void){return 1;}
static void access_error(void){fprintf(stderr,"Serial access did not become ready (Windows error %d). Close other serial applications.\n",open_error);}
static int send_bytes(const unsigned char *p,unsigned size){DWORD n=0;return WriteFile(port,p,size,&n,0)&&n==size;}
static int receive_bytes(unsigned char *p,unsigned size){DWORD n=0;return ReadFile(port,p,size,&n,0)?(int)n:-1;}
#else
static int read_text(const char *base,const char *leaf,char *out,size_t size){char path[1024];snprintf(path,sizeof path,"%s/%s",base,leaf);FILE *f=fopen(path,"r");if(!f)return 0;int ok=fgets(out,(int)size,f)!=NULL;fclose(f);if(ok)out[strcspn(out,"\r\n")]=0;return ok;}
static int discover(void){
    choice_count=0;DIR *dir=opendir("/sys/class/tty");if(!dir)return -1;int count=0;struct dirent *e;
    while((e=readdir(dir))){
        if(strncmp(e->d_name,"ttyACM",6))continue;
        char path[1024],resolved[4096],vendor[32],product[32],serial[80],name[256];
        snprintf(path,sizeof path,"/sys/class/tty/%s/device",e->d_name);if(!realpath(path,resolved))continue;
        for(unsigned n=0;n<6;n++){
            if(read_text(resolved,"idVendor",vendor,sizeof vendor)&&read_text(resolved,"idProduct",product,sizeof product)&&
               !strcmp(vendor,"1209")&&!strcmp(product,"0001")&&read_text(resolved,"serial",serial,sizeof serial)){
                if(strlen(e->d_name)+6>=sizeof name)break;snprintf(name,sizeof name,"/dev/%s",e->d_name);
                char label[128]="Compatible detector";
                if(!read_text(resolved,"product",label,sizeof label))strcpy(label,"Compatible detector");
                count+=candidate(serial,name,label);break;
            }
            char *slash=strrchr(resolved,'/');if(!slash)break;*slash=0;
        }
    }
    closedir(dir);return count;
}
static int open_port(void){
    open_retryable=0;
    port=open(port_name,O_RDWR|O_NOCTTY|O_NONBLOCK|O_CLOEXEC);
    if(port<0){open_error=errno;open_retryable=errno==EACCES||errno==EPERM||errno==ENOENT;return 0;}
    if(flock(port,LOCK_EX|LOCK_NB)||ioctl(port,TIOCEXCL)){
        fprintf(stderr,"Serial exclusive access failed: %s. Close other serial users.\n",strerror(errno));return 0;
    }
    struct termios t;if(tcgetattr(port,&t))return 0;cfmakeraw(&t);cfsetispeed(&t,B115200);cfsetospeed(&t,B115200);
    t.c_cflag|=CLOCAL|CREAD;t.c_cflag&=~CRTSCTS;t.c_cc[VMIN]=0;t.c_cc[VTIME]=0;
    if(tcsetattr(port,TCSANOW,&t))return 0;int bits=TIOCM_DTR;return ioctl(port,TIOCMBIS,&bits)==0;
}
static int close_port(void){int ok=1;if(port>=0){int bits=TIOCM_DTR;ok=ioctl(port,TIOCMBIC,&bits)==0;if(close(port))ok=0;port=-1;}return ok;}
static int port_open(void){return port>=0;}
static int permission_ready(void){struct stat node;if(stat(port_name,&node)){open_error=errno;return 0;}if(!S_ISCHR(node.st_mode)){open_error=ENODEV;return 0;}if(access(port_name,R_OK|W_OK)){open_error=errno;return 0;}return 1;}
static void access_error(void){detector_serial_open_error(stderr,port_name,open_error);}
static int send_bytes(const unsigned char *p,unsigned size){return write(port,p,size)==(ssize_t)size;}
static int receive_bytes(unsigned char *p,unsigned size){ssize_t n=read(port,p,size);if(n<0&&(errno==EAGAIN||errno==EINTR))return 0;return (int)n;}
#endif
static uint32_t u32(const unsigned char *b){return (uint32_t)b[0]|(uint32_t)b[1]<<8|(uint32_t)b[2]<<16|(uint32_t)b[3]<<24;}
static void put32(unsigned char *b,uint32_t v){for(unsigned n=0;n<4;n++)b[n]=(unsigned char)(v>>(n*8));}
static uint32_t crc32(const unsigned char *p,unsigned size){uint32_t c=~0U;while(size--){c^=*p++;for(unsigned n=0;n<8;n++)c=(c>>1)^(0xedb88320U&-(c&1));}return ~c;}
static int bcd(unsigned n){return (n&15)>9||(n>>4)>9?-1:(int)((n>>4)*10+(n&15));}
static double calendar(uint32_t tr,uint32_t dr,uint32_t ssr){
    if((tr&~0x3f7f7fU)||(dr&~0xffff3fU))return -1;
    int y=bcd(dr>>16)+2000,m=bcd((dr>>8)&31),d=bcd(dr&63),h=bcd(tr>>16),min=bcd((tr>>8)&127),s=bcd(tr&127);
    if(y<2000||y>2099||m<1||m>12||h<0||h>23||min<0||min>59||s<0||s>59)return -1;
    const int days[]={31,28,31,30,31,30,31,31,30,31,30,31};int leap=y%4==0;
    if(d<1||d>days[m-1]+(m==2&&leap))return -1;
    int n=0;for(int yy=2000;yy<y;yy++)n+=365+(yy%4==0);
    for(int mm=1;mm<m;mm++)n+=days[mm-1]+(mm==2&&leap);n+=d-1;
    if(((dr>>13)&7)!=(unsigned)((n+5)%7+1))return -1;
    return 946684800.0+(double)n*86400+h*3600+min*60+s+((-ssr)&1023)/1024.0;
}
static int decode_payload(const unsigned char payload[128],uint32_t sequence,uint32_t words[32],int dust){
    for(unsigned n=0;n<32;n++)words[n]=u32(payload+4*n);
    char actual[25];snprintf(actual,sizeof actual,"%08X%08X%08X",words[16],words[17],words[18]);
    if(words[0]!=0x32544443||words[1]<1||words[1]>4||words[2]!=128||strcmp(actual,uid)||words[4]>6||words[5]>(dust?6U:5U)||words[14]>1||words[19]>3)return 0;
    if(words[1]==2&&(words[25]!=sequence||!sequence||words[26]!=1))return 0;
    if(words[1]==3)return !dust&&(words[25]==10||words[25]==11)&&words[31]==1;
    if(words[1]==4)return dust&&words[25]==10&&words[31]==0x54535544U;
    for(unsigned n=words[1]==1?25:27;n<32;n++)if(words[n])return 0;return 1;
}
static int decode_reply(const unsigned char reply[192],uint32_t sequence,uint32_t words[32]){
    unsigned char digest[32];
    if(memcmp(reply,"CDS1",4)||u32(reply+4)!=sequence||u32(reply+8)||u32(reply+12)||u32(reply+16)||u32(reply+20)!=128||u32(reply+24)||u32(reply+28))return 0;
    struct sha256_state sha;sha256_start(&sha);sha256_update(&sha,reply+64,128);sha256_finish(&sha,digest);
    return !memcmp(digest,reply+32,32)&&decode_payload(reply+64,sequence,words,0);
}
/* Cough retains its SHA envelope; Dust's existing transport sends raw CDT2.
 * Read the prefix first, then exactly that family's bounded response length. */
static int receive_frame(unsigned char reply[192],unsigned *length,int (*reader)(unsigned char *,unsigned)){
    double deadline=monotonic()+3;unsigned used=0,wanted=4;*length=0;
    while(used<wanted&&monotonic()<deadline){
        int n=reader(reply+used,wanted-used);if(n<0||(unsigned)n>wanted-used)return 0;
        used+=(unsigned)n;if(!n)pause_ms(5);
        if(used==4&&wanted==4){
            if(!memcmp(reply,"CDS1",4))wanted=192;
            else if(!memcmp(reply,"CDT2",4))wanted=128;
            else return 0;
        }
    }
    *length=used;return used==wanted&&monotonic()<deadline;
}
static unsigned reply_length;
static int decode_frame(const unsigned char *reply,unsigned length,uint32_t sequence,uint32_t words[32]){
    if(length==192)return decode_reply(reply,sequence,words);
    return length==128&&decode_payload(reply,sequence,words,1);
}
static int exchange(unsigned op,uint32_t sequence,uint32_t utc,uint32_t words[32]){
    unsigned char request[24]={0},reply[192];memcpy(request,"CDT1",4);
    put32(request+4,op);put32(request+8,sequence);put32(request+12,utc);put32(request+20,crc32(request,20));
    if(!send_bytes(request,sizeof request))return 0;
    unsigned used=0;
    if(!receive_frame(reply,&used,receive_bytes)||(reply_length&&used!=reply_length)||
       !decode_frame(reply,used,sequence,words)||
       !(op==4?(words[1]==3||words[1]==4):words[1]==(op==3?2U:1U)))return 0;
    if(!reply_length){if(op!=4)return 0;reply_length=used;}
    return 1;
}
#ifdef DETECTOR_CLOCK_WORKFLOW_TEST
#include "detector_clock_workflow_io.h"
#endif
static int select_device(void){
    double end=monotonic()+20;int count=0;
    do{count=discover();if(count)break;pause_ms(100);}while(monotonic()<end);
    if(count<1||count>16||choice_count!=(unsigned)count){fputs("No unique compatible device selection is available. Check USB and --serial.\n",stderr);return 0;}
    if(count>1){
        puts("Available devices (USB names; firmware identity is checked after selection):");
        for(int n=0;n<count;n++)printf("  %d. %s | %s | %s\n",n+1,choices[n].label,choices[n].uid,choices[n].port);
        if(!interactive()){fputs("Select a device with --serial 24_HEX_UID. No device was opened.\n",stderr);return 0;}
        char line[64],tail;unsigned selected;
        printf("Select device [1-%d]: ",count);fflush(stdout);
        if(!fgets(line,sizeof line,stdin)||sscanf(line,"%u %c",&selected,&tail)!=1||!selected||selected>(unsigned)count)return 0;
        strcpy(selected_uid,choices[selected-1].uid);
    }else strcpy(selected_uid,choices[0].uid);
    return 1;
}
static int wait_device(int present){double end=monotonic()+30;while(monotonic()<end){int n=discover();if(n<0||n>1)return 0;if((n==1)==present)return 1;pause_ms(100);}return 0;}
static int wait_port(void){
    double end=monotonic()+20;int seen_now=0;
    while(monotonic()<end){
        int n=discover();if(n<0||n>1){fputs("Device selection failed; with multiple detectors use --serial.\n",stderr);return 0;}
        seen_now=n==1;
        if(seen_now){
            if(!selected_uid[0])strcpy(selected_uid,uid);
            if(permission_ready()){
                if(open_port())return 1;
                if(!open_retryable)return 0;
            }
        }
        pause_ms(100);
    }
    if(seen_now)access_error();else fputs("The selected detector did not appear. Check its USB connection.\n",stderr);
    return 0;
}
static int remains_present(void){double end=monotonic()+1;while(monotonic()<end){if(discover()!=1)return 0;pause_ms(100);}return 1;}
static int set_answer(char *answer){answer[strcspn(answer,"\r\n")]=0;upper(answer);return !strcmp(answer,"SET");}
static void verdict(int ok,const char *message){
    int colour=0;
    if(!getenv("NO_COLOR")){
#ifdef _WIN32
        DWORD mode;HANDLE out=GetStdHandle(STD_OUTPUT_HANDLE);
        if(GetConsoleMode(out,&mode))colour=SetConsoleMode(out,mode|ENABLE_VIRTUAL_TERMINAL_PROCESSING)!=0;
#else
        const char *term=getenv("TERM");colour=isatty(STDOUT_FILENO)&&term&&strcmp(term,"dumb");
#endif
    }
    printf("\n%s%s%s: %s\n",colour?(ok?"\033[32m":"\033[31m"):"",ok?"PASS":"FAIL",colour?"\033[0m":"",message);
    fflush(stdout);
}
static int offset(const uint32_t *w,double first,double last){
    double rtc=calendar(w[11],w[12],w[13]);if(!w[14]||rtc<0||last<first||last-first>3)return 0;
    double lo=rtc-last,hi=rtc+1.0/1024-first;
    printf("Clock difference: %+.3f to %+.3f seconds.\n",lo,hi);
    if(verbose)printf("Read exchange: %.3f ms.\n",(last-first)*1000);
    return lo>=-3&&hi<=3;
}
static int self_test(void){
    const unsigned char text[]="123456789";unsigned char digest[32];struct sha256_state s;
    const unsigned char expected[32]={0x15,0xe2,0xb0,0xd3,0xc3,0x38,0x91,0xeb,0xb0,0xf1,0xef,0x60,0x9e,0xc4,0x19,0x42,0x0c,0x20,0xe3,0x20,0xce,0x94,0xc6,0x5f,0xbc,0x8c,0x33,0x12,0x44,0x8e,0xb2,0x25};
    sha256_start(&s);sha256_update(&s,text,9);sha256_finish(&s,digest);
    if(crc32(text,9)!=0xcbf43926||memcmp(digest,expected,32))return 0;
    for(unsigned phase=0;phase<1024;phase++)if(calendar(1,0xc101,0U-phase)!=946684801.0+phase/1024.0)return 0;
    return calendar(0x235959,0x248229,0)==1709251199.0&&calendar(0x99,0xc101,0)<0;
}
int main(int argc,char **argv){
    int status=0,test=0,identify=0,explicit_action=0,ok=0,uncertain_queue=0;
    char expected_build[41]={0};unsigned expected_board=0;
    int attempted=0,verified=0,have_receipt=0,files=0,closed=0,connected=0;const char *failure="Clock check failed.";
    uint32_t before[32],queued[32],actual[32],finish[32],sequence=0;const uint32_t *receipt=0;
    for(int n=1;n<argc;n++){
        if(!strcmp(argv[n],"--status")){status=1;explicit_action++;}
        else if(!strcmp(argv[n],"--set")){explicit_action++;}
        else if(!strcmp(argv[n],"--self-test")){test=1;explicit_action++;}
        else if(!strcmp(argv[n],"--identify")){identify=1;explicit_action++;}
        else if(!strcmp(argv[n],"--expect-build")&&n+1<argc&&hex_valid(argv[n+1],40)){strcpy(expected_build,argv[++n]);upper(expected_build);}
        else if(!strcmp(argv[n],"--expect-board")&&n+1<argc&&(!strcmp(argv[n+1],"10")||!strcmp(argv[n+1],"11"))){expected_board=(unsigned)atoi(argv[++n]);}
        else if(!strcmp(argv[n],"--verbose")){verbose=1;}
        else if(!strcmp(argv[n],"--serial")&&n+1<argc&&uid_valid(argv[n+1])){strcpy(selected_uid,argv[++n]);upper(selected_uid);}
        else{puts("Usage: detector-clock [--set | --status | --self-test | --identify] [--serial 24_HEX_UID] [--verbose]\nIdentity checks: --identify --expect-build 40_HEX_BUILD --expect-board 11");return 2;}
    }
    if(explicit_action>1){fputs("Choose one action.\n",stderr);return 2;}
    if(!identify&&(expected_build[0]||expected_board)){fputs("Expected build/board requires --identify.\n",stderr);return 2;}
    if(test){ok=self_test();puts(ok?"Protocol CRC/SHA/calendar/1024-phase self-test PASS":"Self-test FAILED");return !ok;}
    puts("CoughDetector / DustMonitor clock\nFinish recording and close file transfers before continuing.");
    if(!select_device()){failure="Device selection failed. No SET request was sent.";goto done;}
    puts("Connecting...");
    if(!wait_port()){failure="Initial serial access failed. No SET request was sent.";goto done;}
    connected=1;
    if(verbose)printf("Detector %s on %s\n",uid,port_name);
    sequence=(uint32_t)(uint64_t)(utc_now()*1000)^(uint32_t)(uint64_t)(monotonic()*1000000);if(!sequence)sequence=1;
    double first=utc_now();if(!exchange(4U,sequence,0,before)){failure="Initial status failed. No SET request was sent.";goto done;}double last=utc_now();
    have_receipt=1;receipt=before;
    device_name=before[1]==4?"DustMonitor":"CoughDetector";
    printf("Selected: %s | %s | %s\n",device_name,uid,port_name);
    if(!explicit_action){
        char answer[32];printf("Type SET to use this computer's UTC: ");fflush(stdout);
        if(!fgets(answer,sizeof answer,stdin)||!set_answer(answer)){failure="Canceled. No SET request was sent.";goto done;}
    }
    if(identify){
        char actual_build[41];uint32_t any=0;
        for(unsigned n=0;n<5;n++){snprintf(actual_build+8*n,9,"%08X",before[26+n]);any|=before[26+n];}
        ok=any&&!before[19]&&!before[20]&&!before[21]&&
            (!expected_build[0]||!strcmp(actual_build,expected_build))&&(!expected_board||before[25]==expected_board);
        verified=ok;printf("Firmware build: %s; board v%u.%u.\n",actual_build,before[25]/10,before[25]%10);
        failure="Running firmware does not match this package or is faulted.";goto done;
    }
    if(status){ok=offset(before,first,last);verified=ok;failure="Clock is untrusted or outside the +/-3 second bound.";goto done;}
    if(!exchange(0U,sequence,0,before)){have_receipt=0;failure="Status refresh failed. No SET request was sent.";goto done;}
    if((before[4]!=0&&before[4]!=5&&before[4]!=6)||before[19]||before[20]||before[21]){failure="Clock is busy or faulted. No SET request was sent.";goto done;}
    /* Dust requires increasing SET identities within a boot. The fresh QUERY
     * supplies the last accepted value; never choose a random older identity. */
    if(before[3]==UINT32_MAX){failure="Clock request sequence is exhausted. No SET request was sent.";goto done;}
    sequence=before[3]+1;
    double requested_at=utc_now();if(requested_at<946684800||requested_at>=4102444800.0){failure="Computer UTC is outside the supported range. No SET request was sent.";goto done;}
    /* Whole-second protocol: send near the NEXT host second instead of
     * systematically losing up to999ms by truncating an arbitrary instant.
     * The fresh readback still bounds USB/set latency; this is no accuracy promise. */
    double next_second=(uint32_t)requested_at+1.0,until=monotonic()+1.2;
    while((requested_at=utc_now())<next_second&&monotonic()<until)pause_ms(1);
    if(requested_at<next_second||requested_at-next_second>.050){failure="Computer timing was interrupted. No SET request was sent.";goto done;}
    if(verbose)printf("Request sampled %.3f ms after the second boundary.\n",(requested_at-next_second)*1000);
    uint32_t requested=(uint32_t)requested_at;uncertain_queue=1;attempted=1;have_receipt=0;
    if(!exchange(1,sequence,requested,queued)||queued[3]!=sequence||queued[4]!=1||queued[5]||queued[6]!=requested||queued[15]!=before[15]||queued[22]!=before[22]+1||queued[19]!=3){failure="SET receipt is unconfirmed; the request was not repeated.";puts("Waiting for the pending request to expire...");goto done;}
    uncertain_queue=0;
    if(!close_port()){failure="Serial release failed after SET acceptance; setting is unconfirmed.";goto done;}
    puts("Setting accepted. Waiting for readback...");
    if(!wait_device(0)||!wait_port()){failure="SET was accepted, but readback access failed. The request was not repeated.";goto done;}
    if(verbose)printf("Readback port: %s\n",port_name);
    first=utc_now();if(!exchange(0,sequence,0,actual)){failure="Readback failed after SET acceptance; setting is unconfirmed.";goto done;}last=utc_now();
    have_receipt=1;receipt=actual;
    if(actual[3]!=sequence||actual[4]!=4||actual[5]||actual[19]||actual[20]||actual[21]||!actual[14]||actual[15]!=before[15]+1||actual[22]!=before[22]+1||actual[6]!=requested||actual[7]<requested||actual[7]>requested+9||actual[8]!=queued[24]||actual[24]!=queued[24]+1||actual[9]!=1){failure="Readback did not verify exactly one completed setting.";goto done;}
    ok=offset(actual,first,last);verified=ok;failure="Clock readback is outside the +/-3 second bound.";
done:
    if(uncertain_queue)pause_ms(11000);
    if(port_open()&&have_receipt&&!uncertain_queue&&!receipt[19]&&!receipt[20]&&!receipt[21]){
        files=exchange(3,sequence,0,finish)&&finish[25]==sequence&&finish[26]==1&&
            finish[24]==receipt[24]&&finish[15]==receipt[15]&&finish[22]==receipt[22]&&
            finish[3]==receipt[3]&&finish[4]==receipt[4]&&!finish[19]&&!finish[20]&&!finish[21];
        if(!files&&ok){ok=0;failure="Clock verified, but file-session cleanup was not accepted.";}
    }
    closed=close_port();
    if(!closed&&ok){ok=0;failure="Clock verified, but serial release failed.";}
    if(files&&closed&&!remains_present()){files=0;if(ok){ok=0;failure="Clock verified, but USB disappeared during cleanup.";}}
    if(ok&&(!verified||!files||!closed)){ok=0;failure="Clock verification or cleanup is incomplete.";}
    if(verbose)printf("SET sent: %d; UTC verified: %d; FINISH accepted: %d; serial released: %d.\n",attempted,verified,files,closed);
    verdict(ok,ok?(identify?"Firmware identity verified; serial released and file access enabled.":status?"UTC checked; serial released and file access enabled.":"UTC set and verified; serial released and file access enabled."):failure);
    if(!files&&connected)puts("Reconnect the detector's USB cable to restore file access.");
    final_key();
    return !ok;
}
