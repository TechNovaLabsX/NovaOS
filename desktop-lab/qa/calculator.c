#include <assert.h>
#include <string.h>
#include <stdio.h>
#include "../src/workspace.h"
static void expect(const char *keys,const char *result){
 struct nova_calculator c={0};char out[24];
 for(;*keys;keys++)nova_calc_press(&c,*keys);
 nova_calc_text(&c,out);assert(strcmp(out,result)==0);
}
int main(void){
 expect("12+3=","15"); expect("3-8=","-5"); expect("12*4=","48");
 expect("9/2=","4");expect("9/0=","DIVIDE BY ZERO");
 expect("9/0=5C7","7");expect("99999999+1=","NUMBER TOO LARGE");
 expect("99999999*99999999=","NUMBER TOO LARGE");
 expect("123\b+1=","13");expect("2+3*4=","20");expect("6+*2=","12");
 expect("999999999","99999999");
 puts("PASS arithmetic, signs, overflow, zero division, clear and chained entry");
}
