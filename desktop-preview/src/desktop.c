/* Native keyboard-driven Nova desktop prototype. No external runtime. */
#include "desktop.h"
#include "raster.h"
#include <stdint.h>

enum { DARK=1, PANEL, BORDER, TEXT, CYAN, MUTED, INSET, ALT, WHITE };
enum { DESK, FILES, TERM, PREF };
static const nova_surface screen={(volatile uint8_t*)0xa0000,320,200,320};
static uint8_t active, selection, viewing, accent=CYAN;
static char edit[38], response[80];
static uint8_t used;
static struct {const char *name; const char *first; const char *second;} const files[]={
 {"WELCOME.TXT","WELCOME TO NOVA OS.","THIS FILE IS PART OF THE OS IMAGE."},
 {"HELP.TXT","F1 FILES. F2 TERMINAL. F3 SETTINGS.","ESC RETURNS TO THE DESKTOP."},
 {"RELEASE.TXT","NOVA OS. LEGACY BIOS. I386.","READ-ONLY IMAGE FILES IN THIS BUILD."}
};
/* Original 5x7 block lettering; lower-case folds to the same glyphs. */
static const uint8_t glyphs[36][7]={
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{15,16,16,16,16,16,15},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {15,16,16,23,17,17,14},{17,17,17,31,17,17,17},{31,4,4,4,4,4,31},
 {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,27,17},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,1,14}
};
static void port(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static uint8_t read_port(uint16_t p){uint8_t b;__asm__ volatile("inb %1,%0":"=a"(b):"Nd"(p));return b;}
static void serial_msg(const char *s){
 while(*s){for(unsigned i=0;i<40000;i++)if(read_port(0x3fd)&32){port(0x3f8,(uint8_t)*s);break;}s++;}
}
static void box(int x,int y,int w,int h,uint8_t c){nova_rectangle(screen,x,y,w,h,c);}
static void word(int x,int y,const char *s,uint8_t color,int scale){
 for(;*s && x < 316; s++, x+=6*scale){
  char c=*s;
  if(c>='a'&&c<='z')c=(char)(c-'a'+'A');
  const uint8_t *g=0;
  static const uint8_t minus[]={0,0,0,31,0,0,0};
  static const uint8_t colon[]={0,4,4,0,4,4,0};
  static const uint8_t dot[]={0,0,0,0,0,12,12};
  static const uint8_t next[]={16,8,4,2,4,8,16};
  if(c>='A'&&c<='Z')g=glyphs[c-'A'];else if(c>='0'&&c<='9')g=glyphs[c-'0'+26];
  else if(c=='-')g=minus;else if(c==':')g=colon;else if(c=='.')g=dot;else if(c=='>')g=next;
  if(g)for(int r=0;r<7;r++)for(int k=0;k<5;k++)if(g[r]&(16>>k))box(x+k*scale,y+r*scale,scale,scale,color);
 }
}
static void palette(void){
 static const uint8_t values[][3]={{1,2,4},{3,6,11},{5,10,17},{11,20,28},{53,59,62},
  {11,56,57},{34,43,49},{2,4,8},{49,41,62},{62,62,63}};
 port(0x3c8,0);
 for(unsigned i=0;i<sizeof(values)/sizeof(values[0]);i++)for(unsigned k=0;k<3;k++)port(0x3c9,values[i][k]);
}
static void dock(void){
 static const char *const labels[]={"F1 FILES","F2 TERMINAL","F3 SETTINGS"};
 for(unsigned i=0;i<3;i++){
  int x=20+(int)i*96;
  box(x,171,90,23,active==i+1?accent:BORDER);
  box(x+1,172,88,21,PANEL);
  word(x+8,179,labels[i],active==i+1?accent:TEXT,1);
 }
}
static void window(const char *title){
 box(17,32,286,128,BORDER);box(18,33,284,126,PANEL);box(18,33,284,19,BORDER);
 word(28,39,title,WHITE,1);word(249,39,"ESC",MUTED,1);
}
static void draw(void){
 box(0,0,320,200,DARK);box(0,0,320,20,PANEL);
 word(12,7,"NOVA OS",accent,1);word(219,7,"I386  PREVIEW",MUTED,1);
 if(active==DESK){
  for(int i=0;i<36;i++){int x=(i*113+12)%311,y=26+(i*59)%132;box(x,y,1+(i%4==0),1,MUTED);}
  for(int n=1;n<25;n++){box(159-n,80+n,n*2+2,1,BORDER);box(134+n,105+n,51-n*2,1,BORDER);}
  box(159,82,3,43,accent);box(142,104,37,3,accent);
  word(108,132,"NOVA OS",WHITE,2);
  word(81,154,"OPEN AN APP WITH F1 F2 OR F3",MUTED,1);
 }else if(active==FILES){
  window("FILES  -  IMAGE DOCUMENTS");
  if(viewing){
   word(29,67,files[selection].name,accent,1);
   word(29,93,files[selection].first,TEXT,1);
   word(29,106,files[selection].second,TEXT,1);
   word(29,142,"BACKSPACE TO RETURN",MUTED,1);
  }else{
   word(29,61,"READ ONLY",MUTED,1);
   for(unsigned i=0;i<3;i++){
    int y=76+(int)i*17;
    if(i==selection)box(27,y-3,265,14,BORDER);
    word(32,y,files[i].name,i==selection?accent:TEXT,1);
   }
   word(29,140,"ARROWS OR 1-3 SELECT. ENTER OPENS.",MUTED,1);
  }
 }else if(active==TERM){
  window("TERMINAL  -  NATIVE COMMANDS");
  box(28,61,264,83,INSET);
  word(33,70,"HELP    LS    INFO    CLEAR",accent,1);
  word(33,90,response,TEXT,1);
  word(33,115,">",accent,1);word(43,115,edit,WHITE,1);
  box(43+used*6,125,5,1,accent);
 }else{
  window("SETTINGS  -  SESSION");
  word(29,70,"APPEARANCE",accent,1);
  box(30,88,13,9,CYAN);word(50,89,"1 CYAN",TEXT,1);
  box(30,106,13,9,ALT);word(50,107,"2 VIOLET",TEXT,1);
  word(29,133,"CHANGES APPLY UNTIL NEXT BOOT.",MUTED,1);
 }
 dock();
}
static int same(const char *a,const char *b){while(*a && *a==*b){a++;b++;}return *a==*b;}
static void copy(char *dst,const char *src,unsigned n){unsigned i=0;for(;i+1<n&&src[i];i++)dst[i]=src[i];dst[i]=0;}
static void apply_command(void){
 if(same(edit,"help"))copy(response,"HELP LS INFO CLEAR",sizeof response);
 else if(same(edit,"ls"))copy(response,"WELCOME.TXT HELP.TXT RELEASE.TXT",sizeof response);
 else if(same(edit,"info"))copy(response,"NOVA OS I386 DESKTOP PREVIEW",sizeof response);
 else if(same(edit,"clear")||!used)response[0]=0;
 else copy(response,"UNKNOWN COMMAND. TRY HELP.",sizeof response);
 serial_msg("terminal: ");serial_msg(response);serial_msg("\n");
 used=0;edit[0]=0;
}
static const char keys[58]={
 [2]='1',[3]='2',[4]='3',[5]='4',[6]='5',[7]='6',[8]='7',[9]='8',[10]='9',[11]='0',
 [12]='-',[14]='\b',[16]='q',[17]='w',[18]='e',[19]='r',[20]='t',[21]='y',[22]='u',[23]='i',[24]='o',[25]='p',
 [28]='\n',[30]='a',[31]='s',[32]='d',[33]='f',[34]='g',[35]='h',[36]='j',[37]='k',[38]='l',
 [44]='z',[45]='x',[46]='c',[47]='v',[48]='b',[49]='n',[50]='m',[57]=' '
};
static void key(uint8_t scan, uint8_t extra){
 if(!extra&&scan==1){active=DESK;viewing=0;serial_msg("desktop: home\n");draw();return;}
 if(!extra&&scan>=59&&scan<=61){
  active=(uint8_t)(scan-58);viewing=0;
  serial_msg(active==FILES?"desktop: files\n":active==TERM?"desktop: terminal\n":"desktop: settings\n");
  draw();return;
 }
 char c=(!extra&&scan<sizeof(keys))?keys[scan]:0;
 if(active==FILES){
  if(viewing && c=='\b'){viewing=0;}
  else if(!viewing && c=='\n'){viewing=1;serial_msg("file: ");serial_msg(files[selection].name);serial_msg(" ");serial_msg(files[selection].first);serial_msg("\n");}
  else if(!viewing && c>='1' && c<='3')selection=(uint8_t)(c-'1');
  else if(!viewing && extra && scan==72)selection=(uint8_t)((selection+2)%3);
  else if(!viewing && extra && scan==80)selection=(uint8_t)((selection+1)%3);
  else return;
 }else if(active==TERM){
  if(c=='\n')apply_command();
  else if(c=='\b'&&used)edit[--used]=0;
  else if(c>=32 && used+1u<sizeof(edit)){edit[used++]=c;edit[used]=0;}
  else return;
 }else if(active==PREF&&(c=='1'||c=='2')){
  accent=c=='1'?CYAN:ALT;
  serial_msg(c=='1'?"accent: cyan\n":"accent: violet\n");
 }else return;
 draw();
}
void nova_desktop(void){
 uint8_t extra=0;
 palette();draw();serial_msg("Nova OS native desktop ready\n");
 for(;;){
  unsigned s=read_port(0x64);
  if(!(s&1)){__asm__ volatile("pause");continue;}
  uint8_t v=read_port(0x60);
  if(s&0x20)continue;
  if(v==0xe0){extra=1;continue;}
  if(!(v&0x80))key(v,extra);
  extra=0;
 }
}
