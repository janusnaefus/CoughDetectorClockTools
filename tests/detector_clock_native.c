#define main clock_program_main
#include "../source/detector_clock.c"
#undef main
#include <assert.h>
static void seal(unsigned char *reply){struct sha256_state s;sha256_start(&s);sha256_update(&s,reply+64,128);sha256_finish(&s,reply+32);}
static const unsigned char *wire;static unsigned wire_at,wire_bytes,fragment;
static int wire_read(unsigned char *p,unsigned n){
    if(n>fragment)n=fragment;if(n>wire_bytes-wire_at)n=wire_bytes-wire_at;
    memcpy(p,wire+wire_at,n);wire_at+=n;return (int)n;
}
static void fragmented(const unsigned char *p,unsigned bytes,uint32_t *out){
    for(unsigned chunk=1;chunk<=65;chunk+=16){
        unsigned char got[192];unsigned used=0;wire=p;wire_at=0;wire_bytes=bytes;fragment=chunk;
        assert(receive_frame(got,&used,wire_read)&&used==bytes&&wire_at==bytes);
        assert(!memcmp(got,p,bytes)&&decode_frame(got,used,17,out));
    }
}
int main(void){
    assert(self_test());unsigned char reply[192]={0},bad[192];uint32_t out[32];
    strcpy(uid,"0023001E4731500120353351");memcpy(reply,"CDS1",4);put32(reply+4,17);put32(reply+20,128);
    put32(reply+64,0x32544443);put32(reply+68,1);put32(reply+72,128);
    put32(reply+64+16*4,0x0023001e);put32(reply+64+17*4,0x47315001);put32(reply+64+18*4,0x20353351);seal(reply);
    assert(decode_reply(reply,17,out));assert(!decode_reply(reply,18,out));
    fragmented(reply,192,out);
    for(unsigned n=0;n<192;n++){memcpy(bad,reply,192);bad[n]^=1;assert(!decode_reply(bad,17,out));}
    strcpy(uid,"000000000000000000000000");assert(!decode_reply(reply,17,out));strcpy(uid,"0023001E4731500120353351");
    const unsigned fields[]={0,1,2,4,5,14,19,25};
    const uint32_t values[]={0,2,129,7,6,2,4,1};
    for(unsigned n=0;n<8;n++){memcpy(bad,reply,192);put32(bad+64+fields[n]*4,values[n]);seal(bad);assert(!decode_reply(bad,17,out));}
    memcpy(bad,reply,192);put32(bad+68,2);put32(bad+64+25*4,17);put32(bad+64+26*4,1);seal(bad);
    assert(decode_reply(bad,17,out));put32(bad+64+25*4,18);seal(bad);assert(!decode_reply(bad,17,out));
    memcpy(bad,reply,192);put32(bad+68,3);put32(bad+64+25*4,11);put32(bad+64+31*4,1);seal(bad);
    assert(decode_reply(bad,17,out));put32(bad+64+25*4,12);seal(bad);assert(!decode_reply(bad,17,out));
    memcpy(bad,reply,192);put32(bad+68,4);put32(bad+64+25*4,10);put32(bad+64+31*4,0x54535544U);seal(bad);
    assert(!decode_reply(bad,17,out)); /* Dust does not use a Cough envelope. */
    unsigned char dust[128];memcpy(dust,bad+64,128);
    put32(dust+16*4,0x00260005);strcpy(uid,"002600054731500120353351");
    assert(decode_frame(dust,128,17,out));fragmented(dust,128,out);
    for(unsigned n=0;n<128;n++)assert(!decode_frame(dust,n,17,out));
    put32(dust+31*4,1);assert(!decode_frame(dust,128,17,out));put32(dust+31*4,0x54535544U);
    put32(dust+4,3);assert(!decode_frame(dust,128,17,out));put32(dust+4,4);
    put32(dust+16*4,0x0023001e);assert(!decode_frame(dust,128,17,out));put32(dust+16*4,0x00260005);
    put32(dust+5*4,6);assert(decode_frame(dust,128,17,out));put32(dust+5*4,7);assert(!decode_frame(dust,128,17,out));
    unsigned char got[192];unsigned used=0;wire=dust;wire_at=0;wire_bytes=127;fragment=7;
    assert(!receive_frame(got,&used,wire_read)&&used==127);
    strcpy(uid,"0023001E4731500120353351");
    put32(bad+64+31*4,1);seal(bad);assert(!decode_reply(bad,17,out));
    put32(bad+64+31*4,0x54535544U);put32(bad+64+25*4,11);seal(bad);assert(!decode_reply(bad,17,out));
    char lower[]="set\n",mixed[]="sEt\r\n",wrong[]="settings\n";
    assert(set_answer(lower)&&set_answer(mixed)&&!set_answer(wrong));
    assert(calendar(0,0xc101,0)==946684800.0);assert(calendar(0,0x248230,0)<0);
    puts("PASS: Cough192-byte SHA envelope, Dust128-byte raw identity, fragmented exact receives, truncated refusal, UID/family/sequence/schema guards, CRC and1024 RTC phases; no hardware.");return 0;
}
