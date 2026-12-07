/* Deterministic transport/OS seam for the actual tool workflow. No device I/O. */
static double fake_seconds;
static unsigned fake_opens,fake_closes,fake_sets,fake_queries,fake_finishes,fake_permissions,fake_absent;
static int fake_opened;
static uint32_t fake_request,fake_sequence,fake_last[32];
static int scenario(const char *s){const char *v=getenv("CLOCK_CASE");return v&&!strcmp(v,s);}
static double fake_monotonic(void){return fake_seconds;}
static double fake_utc_now(void){return 946684800.0+fake_seconds;}
static void fake_pause_ms(unsigned n){fake_seconds+=n/1000.0;}
static int fake_discover(void){
    choice_count=0;
    if(scenario("multiple")||scenario("select-dust")){
        int n=candidate("0023001E4731500120353351","COUGH_PORT","CoughDetector SD files");
        n+=candidate("002600054731500120353351","DUST_PORT","DustMonitor SD files");
        if(!fake_sets||!fake_closes||fake_absent)return n;
        fake_absent=1;return 0;
    }
    if(fake_sets&&fake_closes&&!fake_absent){fake_absent=1;return 0;}
    if(fake_finishes&&!fake_opened&&scenario("cleanup-disappear"))return 0;
    const char *id=fake_sets&&fake_closes&&scenario("wrong-uid")?"000000000000000000000000":"0023001E4731500120353351";
    return candidate(id,fake_closes?"RETURN_PORT":"INITIAL_PORT","CoughDetector SD files");
}
static int fake_permission_ready(void){
    ++fake_permissions;open_error=13;
    if(scenario("initial-permission"))return 0;
    if(fake_sets&&fake_closes){
        if(scenario("return-permission"))return 0;
        if(scenario("settling")&&fake_seconds<4)return 0;
    }
    return 1;
}
static int fake_open_port(void){
    open_retryable=0;
    if(scenario("open-race")&&fake_sets&&fake_closes&&fake_permissions<5){open_retryable=1;return 0;}
    ++fake_opens;fake_opened=1;return 1;
}
static int fake_port_open(void){return fake_opened;}
static int fake_close_port(void){
    if(!fake_opened)return 1;
    fake_opened=0;++fake_closes;puts("TEST: serial closed");
    return !(fake_finishes&&scenario("close-failed"));
}
static void fake_access_error(void){fputs("TEST: permissions remain unavailable\n",stderr);}
static void fake_snapshot(uint32_t sequence,uint32_t *w){
    memset(w,0,128);w[0]=0x32544443;w[1]=1;w[2]=128;
    unsigned second=(unsigned)fake_seconds;
    if(scenario("offset"))second+=8;
    w[11]=(second/10)*16+second%10;w[12]=0xc101;w[14]=1;
    w[24]=fake_sets?11:10;
    if(!fake_sets&&scenario("select-dust"))w[3]=127;
    if(!fake_sets&&scenario("sequence-exhausted"))w[3]=UINT32_MAX;
    if(fake_sets){w[3]=sequence;w[4]=4;w[6]=fake_request;w[7]=fake_request;w[8]=10;w[9]=1;w[15]=1;w[22]=1;}
}
static int fake_exchange(unsigned op,uint32_t sequence,uint32_t utc,uint32_t *w){
    if(!fake_opened)return 0;
    if(op==0||op==4){
        ++fake_queries;if(fake_sets&&scenario("readback-failed"))return 0;
        fake_snapshot(sequence,w);if(fake_sets&&scenario("bad-counters"))w[15]=2;
        if(op==4){w[1]=scenario("select-dust")?4:3;w[25]=scenario("select-dust")?10:11;w[31]=scenario("select-dust")?0x54535544U:1;for(unsigned n=26;n<31;n++)w[n]=0x01234567U;}
        memcpy(fake_last,w,128);return 1;
    }
    if(op==1){
        ++fake_sets;fake_request=utc;fake_sequence=sequence;
        fake_snapshot(sequence,w);w[4]=1;w[6]=utc;w[15]=0;w[19]=3;w[24]=10;
        return !scenario("queue-unconfirmed");
    }
    if(op==3){
        ++fake_finishes;memcpy(w,fake_last,128);w[1]=2;w[25]=sequence;w[26]=1;
        return !scenario("old-firmware");
    }
    return 0;
}
#define monotonic fake_monotonic
#define utc_now fake_utc_now
#define pause_ms fake_pause_ms
#define discover fake_discover
#define permission_ready fake_permission_ready
#define open_port fake_open_port
#define close_port fake_close_port
#define port_open fake_port_open
#define access_error fake_access_error
#define exchange fake_exchange
