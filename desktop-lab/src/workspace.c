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
