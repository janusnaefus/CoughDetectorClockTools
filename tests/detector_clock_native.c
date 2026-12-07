#define main clock_program_main
#include "../source/detector_clock.c"
#undef main
#include <assert.h>
static void seal(unsigned char *reply){struct sha256_state s;sha256_start(&s);sha256_update(&s,reply+64,128);sha256_finish(&s,reply+32);}
int main(void){
    assert(self_test());unsigned char reply[192]={0},bad[192];uint32_t out[32];
    strcpy(uid,"0023001E4731500120353351");memcpy(reply,"CDS1",4);put32(reply+4,17);put32(reply+20,128);
    put32(reply+64,0x32544443);put32(reply+68,1);put32(reply+72,128);
    put32(reply+64+16*4,0x0023001e);put32(reply+64+17*4,0x47315001);put32(reply+64+18*4,0x20353351);seal(reply);
    assert(decode_reply(reply,17,out));assert(!decode_reply(reply,18,out));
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
    assert(decode_reply(bad,17,out));put32(bad+64+31*4,1);seal(bad);assert(!decode_reply(bad,17,out));
    put32(bad+64+31*4,0x54535544U);put32(bad+64+25*4,11);seal(bad);assert(!decode_reply(bad,17,out));
    char lower[]="set\n",mixed[]="sEt\r\n",wrong[]="settings\n";
    assert(set_answer(lower)&&set_answer(mixed)&&!set_answer(wrong));
    assert(calendar(0,0xc101,0)==946684800.0);assert(calendar(0,0x248230,0)<0);
    puts("PASS: CRC/SHA, all1024 RTC phases,192 corruption positions, UID/sequence and8 resealed schema negatives; no hardware.");return 0;
}
