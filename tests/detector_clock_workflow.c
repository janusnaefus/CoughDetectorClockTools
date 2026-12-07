#define DETECTOR_CLOCK_WORKFLOW_TEST 1
#define main clock_program_main
#include "../source/detector_clock.c"
#undef main
#include <assert.h>
int main(int argc,char **argv){
    int result=clock_program_main(argc,argv);
    assert(!fake_opened && fake_sets<=1);
    if(scenario("settling")){assert(fake_seconds>=4 && fake_sets==1 && fake_opens==2 && !result);}
    if(scenario("return-permission")||scenario("wrong-uid")){assert(fake_sets==1 && fake_opens==1 && result);}
    if(scenario("initial-permission")||scenario("multiple")){assert(!fake_sets && !fake_opens && result);}
    if(scenario("queue-unconfirmed")){assert(fake_sets==1 && fake_seconds>=12 && result);}
    if(scenario("status")){assert(!fake_sets && fake_finishes==1 && !result);}
    if(scenario("select-dust")){assert(!strcmp(selected_uid,"002600054731500120353351") && fake_sequence==128 && fake_sets==1 && fake_opens==2 && !result);}
    if(scenario("sequence-exhausted")){assert(!fake_sets&&fake_opens==1&&fake_finishes==1&&result);}
    printf("TEST: sets=%u queries=%u finishes=%u opens=%u closes=%u elapsed=%.3f\n",
        fake_sets,fake_queries,fake_finishes,fake_opens,fake_closes,fake_seconds);
    return result;
}
