#include "workspace.h"
static int valid(const struct nova_document *d){
  return d && d->len < NOVA_TEXT_CAP && d->caret<=d->len;
}
int nova_insert(struct nova_document *d,unsigned char c){
  if(!valid(d)||d->len+1>=NOVA_TEXT_CAP||!(c=='\n'||(c>=32&&c<=126)))return 0;
  for(size_t i=d->len;i>d->caret;i--)d->bytes[i]=d->bytes[i-1];
  d->bytes[d->caret++]=c;d->bytes[++d->len]=0;return 1;
}
int nova_backspace(struct nova_document *d){
  if(!valid(d)||!d->caret)return 0;
  --d->caret;
  for(size_t i=d->caret;i<d->len-1;i++)d->bytes[i]=d->bytes[i+1];
  d->bytes[--d->len]=0;return 1;
}
void nova_move(struct nova_document *d,int direction){
  if(!valid(d))return;
  if(direction<0&&d->caret) --d->caret;
  else if(direction>0&&d->caret<d->len) ++d->caret;
}
void nova_snapshot(struct nova_document *dst,const struct nova_document *src){
  if(!dst||!valid(src))return;
  for(size_t i=0;i<src->len;i++)dst->bytes[i]=src->bytes[i];
  dst->bytes[src->len]=0;
  dst->len=src->len;dst->caret=src->caret;
}
static int within(int x,int y){return x>=0&&y>=0&&x<NOVA_CANVAS_W&&y<NOVA_CANVAS_H;}
int nova_draw_stroke(struct nova_sketch *s,int x,int y,int endx,int endy,uint8_t color){
  /* Caller passes clipped canvas coordinates. Reject out-of-canvas strokes. */
  if(!s||!within(x,y)||!within(endx,endy))return 0;
  int dx=x<endx?endx-x:x-endx, dy=y<endy?y-endy:endy-y;
  int sx=x<endx?1:-1,sy=y<endy?1:-1,error=dx+dy;
  for(;;){
    s->pixels[y][x]=color;
    if(x==endx&&y==endy)break;
    int e=2*error;
    if(e>=dy){error+=dy;x+=sx;}
    if(e<=dx){error+=dx;y+=sy;}
  }
  return 1;
}

enum { CALC_ENTRY, CALC_WAIT, CALC_RESULT, CALC_ERROR };
static int32_t calc_abs(int32_t v){return v<0?-v:v;}
static void calc_clear(struct nova_calculator *c){
 c->value=0;c->left=0;c->op=0;c->phase=CALC_ENTRY;c->error=0;
}
static int calc_apply(struct nova_calculator *c){
 int32_t a=c->left,b=c->value,r=0;
 if(c->op=='+')r=a+b;
 else if(c->op=='-')r=a-b;
 else if(c->op=='*'){
  if(b!=0&&calc_abs(a)>NOVA_CALC_MAX/calc_abs(b))goto too_large;
  r=a*b;
 }else if(c->op=='/'){
  if(b==0){c->phase=CALC_ERROR;c->error=1;c->op=0;return 0;}
  r=a/b;
 }
 if(r<-NOVA_CALC_MAX||r>NOVA_CALC_MAX)goto too_large;
 c->value=r;c->op=0;c->phase=CALC_RESULT;return 1;
too_large:
 c->phase=CALC_ERROR;c->error=2;c->op=0;return 0;
}
int nova_calc_press(struct nova_calculator *c,char key){
 if(!c)return 0;
 if(key=='C'||key=='c'){calc_clear(c);return 1;}
 if(c->phase==CALC_ERROR)return 0;
 if(key>='0'&&key<='9'){
  if(c->phase==CALC_RESULT||c->phase==CALC_WAIT){c->value=0;c->phase=CALC_ENTRY;}
  int32_t digit=key-'0';
  if(c->value>(NOVA_CALC_MAX-digit)/10)return 0;
  c->value=c->value*10+digit;return 1;
 }
 if(key=='\b'&&c->phase==CALC_ENTRY){c->value/=10;return 1;}
 if(key=='='||key=='\n'){
  if(!c->op||c->phase!=CALC_ENTRY)return 0;
  calc_apply(c);return 1;
 }
 if(key=='+'||key=='-'||key=='*'||key=='/'){
  if(c->op&&c->phase==CALC_ENTRY&&!calc_apply(c))return 1;
  c->left=c->value;c->op=key;c->phase=CALC_WAIT;return 1;
 }
 return 0;
}
void nova_calc_text(const struct nova_calculator *c,char out[24]){
 if(!c||!out)return;
 if(c->phase==CALC_ERROR){
  const char *msg=c->error==1?"DIVIDE BY ZERO":"NUMBER TOO LARGE";
  while(*msg)*out++=*msg++;
  *out=0;return;
 }
 int32_t v=c->value;
 char rev[9];unsigned n=0;
 if(v<0){*out++='-';v=-v;}
 do{rev[n++]=(char)('0'+v%10);v/=10;}while(v);
 while(n)*out++=rev[--n];
 *out=0;
}
