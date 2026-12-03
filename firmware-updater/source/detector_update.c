/* Release-bound CoughDetector updater. No arbitrary image/address/device input.
 * The package builder generates detector_update_config.h from a sealed image.
 * dfu-util performs bounded page programming; this owner checks identity,
 * preserves the final page suffix, verifies readback, then verifies execution.
 */
#define _DEFAULT_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include "sha256.h"
#include "detector_update_config.h"
#ifndef UPDATE_PROCESS_TIMEOUT_MS
#define UPDATE_PROCESS_TIMEOUT_MS 120000U
#endif
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <direct.h>
static HANDLE owner;
static unsigned process_id(void){return (unsigned)GetCurrentProcessId();}
static int make_dir(const char *p){return _mkdir(p)==0;}
static int acquire(void){owner=CreateMutexA(0,TRUE,"Local\\CoughDetectorUpdater-" UPDATE_UID);if(!owner)return 0;if(GetLastError()==ERROR_ALREADY_EXISTS){CloseHandle(owner);owner=0;return 0;}return 1;}
static void release(void){if(owner){ReleaseMutex(owner);CloseHandle(owner);owner=0;}}
#else
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <sys/file.h>
#include <fcntl.h>
#include <signal.h>
static int owner=-1;
static double monotonic(void){struct timespec t;if(clock_gettime(CLOCK_MONOTONIC,&t))return -1;return t.tv_sec+t.tv_nsec/1e9;}
static unsigned process_id(void){return (unsigned)getpid();}
static int make_dir(const char *p){return mkdir(p,0700)==0;}
static int acquire(void){
    owner=open("/tmp/coughdetector-update-" UPDATE_UID ".lock",O_RDWR|O_CREAT|O_NOFOLLOW|O_CLOEXEC,0600);
    struct stat st;if(owner<0)return 0;
    if(fstat(owner,&st)||!S_ISREG(st.st_mode)||st.st_uid!=getuid()||flock(owner,LOCK_EX|LOCK_NB)){close(owner);owner=-1;return 0;}return 1;
}
static void release(void){if(owner>=0){close(owner);owner=-1;}}
#endif
#define LIMIT 393216U
#define PAGE 8192U
#define PATH_SIZE 4096
static char root[PATH_SIZE],work[PATH_SIZE],backend[PATH_SIZE],clock_tool[PATH_SIZE],usb_path[80];
static unsigned log_index;
struct bytes {unsigned char *data;size_t size;};
static int path_join(char *out,const char *dir,const char *leaf){int n=snprintf(out,PATH_SIZE,"%s/%s",dir,leaf);return n>0&&n<PATH_SIZE;}
static int locate(void){
#ifdef _WIN32
    DWORD n=GetModuleFileNameA(0,root,sizeof root);if(!n||n>=sizeof root)return 0;
#else
    ssize_t n=readlink("/proc/self/exe",root,sizeof root-1);if(n<1||n>=(ssize_t)sizeof root-1)return 0;root[n]=0;
#endif
    char *slash=strrchr(root,'/');char *back=strrchr(root,'\\');if(back&&(!slash||back>slash))slash=back;
    if(!slash)return 0;*slash=0;return 1;
}
static struct bytes read_file(const char *path,size_t maximum){
    struct bytes b={0};FILE *f=fopen(path,"rb");if(!f)return b;
    b.data=malloc(maximum+1);if(!b.data){fclose(f);return b;}
    b.size=fread(b.data,1,maximum+1,f);int bad=ferror(f)||b.size>maximum;if(fclose(f))bad=1;
    if(bad){free(b.data);return (struct bytes){0};}b.data[b.size]=0;return b;
}
static int write_file(const char *path,const void *raw,size_t size){
    FILE *f=fopen(path,"wbx");if(!f)return 0;
    int ok=fwrite(raw,1,size,f)==size;if(fclose(f))ok=0;return ok;
}
static int digest_matches(const struct bytes *b,const char *expected){
    if(!b->data||strlen(expected)!=64)return 0;
    struct sha256_state s;unsigned char digest[32];char hex[65];
    sha256_start(&s);sha256_update(&s,b->data,b->size);sha256_finish(&s,digest);
    for(unsigned n=0;n<32;n++)snprintf(hex+2*n,3,"%02x",digest[n]);return !strcmp(hex,expected);
}
static uint32_t le32(const unsigned char *p){return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
static int image_valid(const struct bytes *b){
    return UPDATE_BOARD==11&&UPDATE_BYTES>8&&UPDATE_BYTES<=LIMIT&&b->size==UPDATE_BYTES&&
        UPDATE_BUILD_OFFSET+41U<=b->size&&digest_matches(b,UPDATE_IMAGE_SHA256)&&
        !memcmp(b->data+UPDATE_BUILD_OFFSET,UPDATE_BUILD_ID,41);
}
static int uid_matches(const struct bytes *b){
    if(!b->data||b->size!=12)return 0;char uid[25];
    snprintf(uid,sizeof uid,"%08X%08X%08X",le32(b->data),le32(b->data+4),le32(b->data+8));return !strcmp(uid,UPDATE_UID);
}
static int select_dfu(char *listing,int explicit_selection){
    unsigned all=0,matched=0;char serial[48];snprintf(serial,sizeof serial,"serial=\"%s\"",UPDATE_DFU_SERIAL);
    for(char *line=listing;line&&*line;){
        char *end=strchr(line,'\n');if(end)*end=0;
        if(!strncmp(line,"Found DFU:",10)&&strstr(line,"[0483:df11]")&&strstr(line,"alt=0,")){
            ++all;
            if(strstr(line,serial)&&strstr(line,"@Internal Flash")&&strstr(line,"/0x08000000/512*08Kg")){
                char *p=strstr(line,"path=\"");if(!p)return 0;p+=6;size_t n=strcspn(p,"\"");
                if(!n||n>=sizeof usb_path||p[n]!='\"')return 0;
                for(size_t k=0;k<n;k++)if(!((p[k]>='0'&&p[k]<='9')||p[k]=='.'||p[k]=='-'))return 0;
                memcpy(usb_path,p,n);usb_path[n]=0;++matched;
            }
        }
        line=end?end+1:NULL;
    }
    return matched==1&&(all==1||explicit_selection);
}
static void verdict(int ok,const char *text){
    int colour=0;if(!getenv("NO_COLOR")){
#ifdef _WIN32
        DWORD mode;HANDLE h=GetStdHandle(STD_OUTPUT_HANDLE);if(GetConsoleMode(h,&mode))colour=SetConsoleMode(h,mode|ENABLE_VIRTUAL_TERMINAL_PROCESSING)!=0;
#else
        const char *term=getenv("TERM");colour=isatty(STDOUT_FILENO)&&term&&strcmp(term,"dumb");
#endif
    }
    printf("\n%s%s%s: %s\n",colour?(ok?"\033[32m":"\033[31m"):"",ok?"PASS":"FAIL",colour?"\033[0m":"",text);fflush(stdout);
}
static int run_process(const char *const *args,const char *log){
#ifdef _WIN32
    char command[16384];size_t used=0;
    for(unsigned n=0;args[n];n++){
        /* All args are fixed tokens or file paths (Windows paths cannot contain
         * a quote). No shell is involved. No argument ends in a backslash. */
        if(strchr(args[n],'"'))return -1;
        int z=snprintf(command+used,sizeof command-used,"%s\"%s\"",n?" ":"",args[n]);
        if(z<0||(size_t)z>=sizeof command-used)return -1;used+=(size_t)z;
    }
    SECURITY_ATTRIBUTES sa={sizeof sa,0,TRUE};
    HANDLE output=CreateFileA(log,GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,0);
    if(output==INVALID_HANDLE_VALUE)return -1;
    HANDLE input=CreateFileA("NUL",GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,&sa,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,0);
    if(input==INVALID_HANDLE_VALUE){CloseHandle(output);return -1;}
    STARTUPINFOA startup={.cb=sizeof startup,.dwFlags=STARTF_USESTDHANDLES,
        .hStdInput=input,.hStdOutput=output,.hStdError=output};PROCESS_INFORMATION pi={0};
    int started=CreateProcessA(args[0],command,0,0,TRUE,CREATE_NO_WINDOW,0,work,&startup,&pi)!=0;CloseHandle(output);CloseHandle(input);
    if(!started)return -1;
    DWORD waited=WaitForSingleObject(pi.hProcess,UPDATE_PROCESS_TIMEOUT_MS),code=1;
    if(waited!=WAIT_OBJECT_0){TerminateProcess(pi.hProcess,124);WaitForSingleObject(pi.hProcess,5000);}
    else GetExitCodeProcess(pi.hProcess,&code);
    CloseHandle(pi.hThread);CloseHandle(pi.hProcess);return waited==WAIT_OBJECT_0?(int)code:124;
#else
    int output=open(log,O_WRONLY|O_CREAT|O_EXCL|O_CLOEXEC,0600);if(output<0)return -1;
    pid_t child=fork();if(child<0){close(output);return -1;}
    if(!child){
        int input=open("/dev/null",O_RDONLY);if(input<0||dup2(input,STDIN_FILENO)<0||dup2(output,STDOUT_FILENO)<0||dup2(output,STDERR_FILENO)<0)_exit(126);
        close(input);close(output);if(chdir(work))_exit(126);execv(args[0],(char *const *)args);_exit(127);
    }
    close(output);double end=monotonic()+UPDATE_PROCESS_TIMEOUT_MS/1000.0;int status;
    for(;;){
        pid_t done=waitpid(child,&status,WNOHANG);if(done==child)return WIFEXITED(status)?WEXITSTATUS(status):128;
        if(done<0&&errno!=EINTR)return -1;
        if(monotonic()>=end){kill(child,SIGKILL);while(waitpid(child,&status,0)<0&&errno==EINTR){}return 124;}
        struct timespec pause={0,100000000};nanosleep(&pause,0);
    }
#endif
}
#ifdef DETECTOR_UPDATE_NATIVE_TEST
#include "detector_update_io.h"
#endif
static int invoke(const char *label,const char *const *args){
    char leaf[80],log[PATH_SIZE];snprintf(leaf,sizeof leaf,"%02u-%s.log",++log_index,label);
    if(!path_join(log,work,leaf))return -1;return run_process(args,log);
}
static int dfu(const char *label,const char *address,const char *direction,const char *file){
    const char *args[20]={backend,"-d",",0483:df11","-S","," UPDATE_DFU_SERIAL,"-p",usb_path,"-a","0","-s",address};
    unsigned n=11;if(direction){args[n++]=direction;args[n++]=file;}args[n]=0;return invoke(label,args);
}
static int copy_helper(const char *name,const char *hash,char *destination){
    char source[PATH_SIZE];if(!path_join(source,root,name)||!path_join(destination,work,name))return 0;
    struct bytes b=read_file(source,8000000);int ok=digest_matches(&b,hash)&&write_file(destination,b.data,b.size);free(b.data);
#ifndef _WIN32
    if(ok&&chmod(destination,0700))ok=0;
#endif
    return ok;
}
int main(int argc,char **argv){
    int check=0,update=0,selected=0,ok=0,written=0;const char *stage="Package validation";
    struct bytes image={0},before={0},readback={0},uid={0},listing={0};unsigned char *program=0;
    char path[PATH_SIZE],program_path[PATH_SIZE],readback_path[PATH_SIZE],address[80];
    for(int n=1;n<argc;n++){
        if(!strcmp(argv[n],"--check"))check=1;
        else if(!strcmp(argv[n],"--update"))update=1;
        else if(!strcmp(argv[n],"--serial")&&n+1<argc&&!strcmp(argv[n+1],UPDATE_UID)){selected=1;++n;}
        else{puts("Usage: detector-update [--check | --update] [--serial " UPDATE_UID "]");return 2;}
    }
    if(check&&update)return 2;
    if(!locate()||!path_join(path,root,"firmware.bin"))goto done;
    image=read_file(path,LIMIT);if(!image_valid(&image))goto done;
    if(!path_join(path,root,UPDATE_DFU_FILE))goto done;before=read_file(path,8000000);
    if(!digest_matches(&before,UPDATE_DFU_SHA256))goto done;free(before.data);before=(struct bytes){0};
    if(!path_join(path,root,UPDATE_CLOCK_FILE))goto done;before=read_file(path,8000000);
    if(!digest_matches(&before,UPDATE_CLOCK_SHA256))goto done;free(before.data);before=(struct bytes){0};
    printf("CoughDetector v1.1 firmware %s\n",UPDATE_VERSION);
    if(check){ok=1;goto done;}
    if(!update){
        puts("Stop recording and close file transfers. Connect USB, then press and release BOOT once.\nPress Enter to install this firmware.");
        char answer[8];if(!fgets(answer,sizeof answer,stdin)||strspn(answer,"\r\n")!=strlen(answer)){stage="Update cancelled";goto done;}
    }
    stage="Exclusive updater access";if(!acquire())goto done;
    char leaf[100];snprintf(leaf,sizeof leaf,"update-evidence-%llu-%u",(unsigned long long)time(0),process_id());
    if(!path_join(work,root,leaf)||!make_dir(work))goto done;
    stage="Verified helper preparation";
    if(!copy_helper(UPDATE_DFU_FILE,UPDATE_DFU_SHA256,backend)||!copy_helper(UPDATE_CLOCK_FILE,UPDATE_CLOCK_SHA256,clock_tool))goto done;
    stage="Detector selection";puts("Checking detector identity...");fflush(stdout);
    const char *list_args[]={backend,"-d",",0483:df11","-l",0};
    if(invoke("list",list_args)||!path_join(path,work,"01-list.log"))goto done;
    listing=read_file(path,1000000);if(!listing.data||!select_dfu((char *)listing.data,selected))goto done;
    stage="MCU identity read";if(!path_join(path,work,"uid.bin"))goto done;
    /* Fixed twelve-byte read only. force bypasses dfu-util's flash-only map,
     * never protection or erase checks. No other force command exists here. */
    if(dfu("uid","0x0BFA0700:12:force","-U",path))goto done;
    uid=read_file(path,12);if(!uid_matches(&uid))goto done;
    stage="Preservation read";if(!path_join(path,work,"before.bin"))goto done;
    if(dfu("before","0x08000000:393216","-U",path))goto done;
    before=read_file(path,LIMIT);if(!before.data||before.size!=LIMIT)goto done;
    size_t span=(image.size+PAGE-1)/PAGE*PAGE;if(span>LIMIT)goto done;
    program=malloc(span);if(!program)goto done;memcpy(program,before.data,span);memcpy(program,image.data,image.size);
    if(!path_join(program_path,work,"program.bin")||!write_file(program_path,program,span))goto done;
    stage="Programming";puts("Installing firmware...");fflush(stdout);written=1;
    if(dfu("program","0x08000000","-D",program_path))goto done;
    stage="Flash verification";puts("Verifying flash...");fflush(stdout);
    if(!path_join(readback_path,work,"readback.bin")||dfu("readback","0x08000000:393216","-U",readback_path))goto done;
    readback=read_file(readback_path,LIMIT);
    if(!readback.data||readback.size!=LIMIT||memcmp(readback.data,image.data,image.size)||
       memcmp(readback.data+image.size,before.data+image.size,LIMIT-image.size))goto done;
    stage="Application restart";puts("Starting and checking firmware...");fflush(stdout);
    /* Leaving ROM can disconnect before dfu-util receives the final status.
     * Its return code alone is not proof: require the matching application. */
    snprintf(address,sizeof address,"0x08000000:leave");(void)dfu("leave",address,0,0);
    const char *identity_args[]={clock_tool,"--identify","--serial",UPDATE_UID,"--expect-board","11","--expect-build",UPDATE_BUILD_ID,0};
    stage="Running firmware verification";if(invoke("identity",identity_args))goto done;
    ok=1;
done:
    release();free(image.data);free(before.data);free(readback.data);free(uid.data);free(listing.data);free(program);
    if(ok)verdict(1,check?"Package verified; no device accessed.":"Firmware installed, read back and running version verified.");
    else{char message[180];snprintf(message,sizeof message,"%s failed. Firmware success is unconfirmed.",stage);verdict(0,message);
        if(written)puts("Keep USB connected. Press BOOT once and run this updater again to recover.");
        if(work[0])printf("Details: %s\n",work);}
    if(!check&&!update){char answer[8];if(!fgets(answer,sizeof answer,stdin))fflush(stdout);}
    return !ok;
}
