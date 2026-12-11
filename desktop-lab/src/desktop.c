/* Native keyboard-driven Nova desktop prototype. No external runtime. */
#include "desktop.h"
#include "raster.h"
#include "workspace.h"
#include <stdint.h>

enum { DARK=1, PANEL, BORDER, TEXT, CYAN, MUTED, INSET, ALT, WHITE };
enum { DESK, FILES, TERM, PREF, EDITOR, SKETCH, CALC };
#define DOCK_LEFT 56
#define DOCK_STEP 115
#define DOCK_WIDTH 108
static const nova_surface screen={(volatile uint8_t*)0xa0000,320,200,320};
static volatile uint32_t *linear;
static unsigned linestride;
static uint8_t redshift,greenshift,blueshift;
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
/* Original lowercase forms, distinct from the uppercase headings. */
static const uint8_t lowercase[26][7]={
 {0,0,14,1,15,17,15},{16,16,22,25,17,17,30},{0,0,14,17,16,17,14},
 {1,1,13,19,17,17,15},{0,0,14,17,31,16,14},{6,9,8,28,8,8,8},
 {0,0,15,17,15,1,14},{16,16,22,25,17,17,17},{4,0,12,4,4,4,14},
 {2,0,6,2,2,18,12},{16,16,18,20,24,20,18},{12,4,4,4,4,4,14},
 {0,0,26,21,21,21,21},{0,0,22,25,17,17,17},{0,0,14,17,17,17,14},
 {0,0,30,17,30,16,16},{0,0,15,17,15,1,1},{0,0,22,25,16,16,16},
 {0,0,15,16,14,1,30},{8,8,28,8,8,9,6},{0,0,17,17,17,19,13},
 {0,0,17,17,17,10,4},{0,0,17,17,21,21,10},{0,0,17,10,4,10,17},
 {0,0,17,17,15,1,14},{0,0,31,2,4,8,31}
};
static void port(uint16_t p,uint8_t v){__asm__ volatile("outb %0,%1"::"a"(v),"Nd"(p));}
static uint8_t read_port(uint16_t p){uint8_t b;__asm__ volatile("inb %1,%0":"=a"(b):"Nd"(p));return b;}
static void serial_msg(const char *s){
 while(*s){for(unsigned i=0;i<40000;i++)if(read_port(0x3fd)&32){port(0x3f8,(uint8_t)*s);break;}s++;}
}
#define WORK_X 58
static int render_x;
static unsigned fb_w=800,fb_h=600;
static int fb_x(int x){return (int)(fb_w-(800u*fb_h/600u))/2+x*(int)fb_h/600;}
static int fb_y(int y){return y*(int)fb_h/600;}
static void physical_box(int x,int y,int w,int h,uint32_t col){
 for(int row=0;row<h;row++){
  volatile uint32_t *dst=linear+(unsigned)(y+row)*linestride+x;
  unsigned n=(unsigned)w;
  __asm__ volatile("cld; rep stosl":"+D"(dst),"+c"(n):"a"(col):"memory");
 }
}

static uint8_t dark_ui=1, skin_app, recent, launcher_open=1;
static char query[23];
static uint8_t qlen,search_on;
static uint32_t color(unsigned c){
 static const uint8_t light[][3]={{58,59,62},{59,60,62},{55,57,60},{55,58,62},{10,14,23},{12,27,54},{24,30,39},{62,62,63},{25,16,48},{5,9,19}};
 static const uint8_t night[][3]={{2,3,6},{4,5,10},{13,15,23},{16,17,27},{53,57,63},{29,51,63},{39,45,58},{5,7,13},{51,42,63},{62,62,63}};
 const uint8_t *r=dark_ui?night[c]:light[c];

 return ((uint32_t)r[0]*255/63<<redshift) |
        ((uint32_t)r[1]*255/63<<greenshift) |
        ((uint32_t)r[2]*255/63<<blueshift);
}
static void wide_box(int x,int y,int w,int h,uint32_t col){
 x+=render_x;
 if(x<0){w+=x;x=0;}if(y<0){h+=y;y=0;}
 if(x>=800||y>=600||w<=0||h<=0)return;
 if(w>800-x)w=800-x;
 if(h>600-y)h=600-y;
 int xx=fb_x(x),yy=fb_y(y);
 physical_box(xx,yy,fb_x(x+w)-xx,fb_y(y+h)-yy,col);
}
static void box(int x,int y,int w,int h,uint8_t c){
 if(linear)wide_box(x,y,w,h,color(c));
 else nova_rectangle(screen,x,y,w,h,c);
}
static void word(int x,int y,const char *s,uint8_t color,int scale){
 for(;*s && x < (linear?795:316); s++, x+=6*scale){
  char c=*s;
  const uint8_t *g=0;
  static const uint8_t minus[]={0,0,0,31,0,0,0};
  static const uint8_t colon[]={0,4,4,0,4,4,0};
  static const uint8_t dot[]={0,0,0,0,0,12,12};
  static const uint8_t next[]={16,8,4,2,4,8,16};
  static const uint8_t slash[]={1,2,2,4,8,8,16};
  static const uint8_t comma[]={0,0,0,0,12,4,8};
  static const uint8_t plus[]={0,4,4,31,4,4,0},times[]={0,0,17,10,4,10,17},equals[]={0,0,31,0,31,0,0};
  if(c>='A'&&c<='Z')g=glyphs[c-'A'];else if(c>='a'&&c<='z')g=lowercase[c-'a'];else if(c>='0'&&c<='9')g=glyphs[c-'0'+26];
  else if(c=='-')g=minus;else if(c==':')g=colon;else if(c=='.')g=dot;else if(c=='>')g=next;else if(c=='/')g=slash;else if(c==',')g=comma;else if(c=='+')g=plus;else if(c=='*')g=times;else if(c=='=')g=equals;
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
static uint32_t hexcolor(unsigned rgb8){
 return (((rgb8>>16)&255)<<redshift)|(((rgb8>>8)&255)<<greenshift)|((rgb8&255)<<blueshift);
}
static void panel(int x,int y,int w,int h,unsigned rgb8){
 if(skin_app&&dark_ui){
  unsigned r=rgb8>>16,g=(rgb8>>8)&255,b=rgb8&255;
  if(r>150&&g>170&&b>185){unsigned d=(255-r)/4;rgb8=((21+d)<<16)|((26+d)<<8)|(45+d+(b-g)/2);}
 }
 wide_box(x,y,w,h,hexcolor(rgb8));
}
/* Rounded surfaces are drawn directly into the native framebuffer. */
static void round_panel(int x,int y,int w,int h,int r,unsigned col){
 for(int row=0;row<h;row++){
  int edge=row<h-1-row?row:h-1-row;
  int inset=0;
  if(edge<r){
   int dy=r-edge;
   while(inset<r&&(r-inset)*(r-inset)+dy*dy>r*r)inset++;
  }
  panel(x+inset,y+row,w-2*inset,1,col);
 }
}
static void card(int x,int y,int w,int h,int r,unsigned edge,unsigned surface){
 round_panel(x,y,w,h,r,edge);
 round_panel(x+1,y+1,w-2,h-2,r-1,surface);
}
static unsigned ui_accent(void){return accent==ALT?0xb2a2fb:0x73ded2;}
static void file_icon(int x,int y,int sel){
 panel(x,y,32,34,sel?0x26b5cb:0x4f879f);
 panel(x+5,y+5,22,24,0x17243a);
 panel(x+9,y+12,14,2,0x78dced);panel(x+9,y+18,14,2,0x78dced);
}
static void wide_window(const char *title){
 card(63,81,665,402,15,0xbac8e4,0xffffff);
 round_panel(65,83,661,44,13,0xe1e9ff);
 panel(65,108,661,19,0xe1e9ff);
 panel(65,126,661,1,0xbac8e4);
 round_panel(80,96,10,10,3,ui_accent());
 word(103,96,title,WHITE,2);
 card(642,91,70,26,7,0xaabbe7,0xf7f9ff);
 word(652,100,"HOME",TEXT,1);
}
#define NOTE_COLS 48
#define NOTE_ROWS 14
#define CANVAS_X 250
#define CANVAS_Y 172
#define CANVAS_SCALE 3
static struct nova_document note,saved_note;
static uint8_t has_saved,note_changed,shift_down;
static struct nova_sketch sketch;
static struct nova_calculator calculator;
static uint8_t paint_color=1,clear_armed;
static const unsigned paint_rgb[]={0x111d30,0x54dae0,0xb1a0f4,0xf3bd82};

static void editor_draw(void){
 wide_window("TEXT EDITOR");
 card(85,142,622,48,9,0x3c5d6d,0xe4ecff);
 word(101,159,"UNTITLED.TXT",TEXT,2);
 panel(415,151,131,30,0xcbdafd);
 panel(557,151,135,30,0xcbdafd);
 word(426,162,"F6 KEEP IN RAM",accent,1);
 word(567,162,"F7 RESTORE COPY",TEXT,1);
 card(85,200,622,217,9,0xb5c5e9,0xf5f7ff);
 unsigned row=0,col=0,focus_row=0,focus_col=0;
 for(unsigned j=0;j<note.caret;j++){
  if(note.bytes[j]=='\n'){row++;col=0;}
  else if(++col==NOTE_COLS){row++;col=0;}
 }
 focus_row=row;focus_col=col;
 unsigned first=focus_row>=NOTE_ROWS?focus_row-NOTE_ROWS+1:0;
 row=0;col=0;
 for(unsigned i=0;i<note.len;i++){
  unsigned char c=note.bytes[i];
  if(c!='\n'&&row>=first&&row<first+NOTE_ROWS){
   char glyph[2]={(char)c,0};word(101+(int)col*12,211+(int)(row-first)*14,glyph,TEXT,2);
  }
  if(c=='\n'){row++;col=0;}
  else if(++col==NOTE_COLS){row++;col=0;}
 }
 panel(101+(int)focus_col*12,223+(int)(focus_row-first)*14,10,2,0x68e3e3);
 word(101,433,note_changed?"EDITED - RAM ONLY":has_saved?"COPY KEPT IN MEMORY":"RAM ONLY - LOST ON REBOOT",MUTED,1);
}
static void sketch_surface(void){
 for(int row=0;row<NOVA_CANVAS_H;row++){
  int col=0;
  while(col<NOVA_CANVAS_W){
   uint8_t c=sketch.pixels[row][col];
   int end=col+1;
   while(end<NOVA_CANVAS_W&&sketch.pixels[row][end]==c)end++;
   panel(CANVAS_X+col*CANVAS_SCALE,CANVAS_Y+row*CANVAS_SCALE,
         (end-col)*CANVAS_SCALE,CANVAS_SCALE,paint_rgb[c&3u]);
   col=end;
  }
 }
}
static void sketch_draw(void){
 wide_window("SKETCH");
 panel(65,127,163,342,0xe9efff);
 word(84,142,"INK",MUTED,1);
 for(unsigned i=1;i<=3;i++){
  int y=166+(int)(i-1)*44;
  panel(83,y,126,37,paint_color==i?0xc2d5ff:0xe1eaff);
  panel(94,y+8,20,20,paint_rgb[i]);
  const char *label=i==1?"1 CYAN":i==2?"2 VIOLET":"3 AMBER";
  word(122,y+15,label,TEXT,1);
 }
 panel(83,332,126,38,0xf5dce7);
 word(90,347,clear_armed?"CLICK AGAIN":"CLEAR SKETCH",WHITE,1);
 word(252,143,"HOLD LEFT BUTTON TO DRAW",MUTED,1);
 panel(CANVAS_X-1,CANVAS_Y-1,NOVA_CANVAS_W*CANVAS_SCALE+2,NOVA_CANVAS_H*CANVAS_SCALE+2,0x628596);
 sketch_surface();
 word(252,437,"SESSION ONLY - NO FILE EXPORT",MUTED,1);
}
static void wide_draw(void);
static const char calc_keys[16]={'7','8','9','/','4','5','6','*','1','2','3','-','C','0','=','+'};
static void calc_draw(void){
 wide_window("CALCULATOR");
 card(105,143,573,68,12,0xbac8e4,0xf1f5ff);
 word(125,152,"RESULT",MUTED,1);
 char result[24];nova_calc_text(&calculator,result);
 word(125,175,result,calculator.error?ALT:WHITE,3);
 if(calculator.op){
  char op[2]={calculator.op,0};word(633,164,op,accent,3);
 }
 for(int i=0;i<16;i++){
  int x=147+(i%4)*124,y=231+(i/4)*47;
  char label[2]={calc_keys[i],0};
  uint32_t shade=i==12?0xf7dbea:i==14?0xb7cff9:i%4==3?0xd1dfff:0xf1f5ff;
  round_panel(x,y+3,109,38,8,0xe0e8fc);
  card(x,y,109,38,8,i==14?0x5882d0:0xb9c8e9,shade);
  word(x+48,y+10,label,WHITE,2);
 }
 word(148,435,"WHOLE NUMBERS. C CLEARS. ESC RETURNS HOME.",MUTED,1);
}
static void calc_input(char c){
 if(nova_calc_press(&calculator,c)){
  if(c=='='||c=='\n'){
   char result[24];nova_calc_text(&calculator,result);
   serial_msg("calculator: ");serial_msg(result);serial_msg("\n");
  }
  wide_draw();
 }
}
static void editor_capture(void){
 nova_snapshot(&saved_note,&note);
 has_saved=1;note_changed=0;
 serial_msg("editor: memory copy kept\n");
}
static void editor_recover(void){
 if(!has_saved)return;
 nova_snapshot(&note,&saved_note);note_changed=0;
 serial_msg("editor: memory copy restored\n");
}
#define NAV_Y(i) (145+47*(i))
static const char *const nav_label[]={"Overview","Files","Terminal","Settings","Editor","Sketch","Calculator"};
static const char *const nav_key[]={"Esc","F1","F2","F3","F4","F5","F8"};
static const uint8_t nav_scan[]={1,59,60,61,62,63,66};
static void key(uint8_t scan,uint8_t extra);
static unsigned abs_u(int v){return v<0?(unsigned)-v:(unsigned)v;}
static unsigned cap(unsigned v,unsigned max){return v>max?max:v;}
static void wallpaper(void){
 /* Render directly over the entire active framebuffer; no scaled screenshot. */
 for(int y=0;y<600;y+=4)for(int x=0;x<800;x+=4){
  int turn=(x-425)*(x-425);
  int curve_a=175+x/7+turn/2100,curve_b=425-x/4+turn/2900;
  unsigned d1=abs_u(y-curve_a),d2=abs_u(y-curve_b),d3=abs_u(y-530+x/8-turn/3100);
  unsigned v1=5100/(23+d1*d1/20),v2=4500/(22+d2*d2/21),v3=3200/(28+d3*d3/16);
  unsigned sun=cap(65u,65u- cap((unsigned)(((x-585)*(x-585)+(y-165)*(y-165))/460),65u));
  unsigned r,g,b;
  if(dark_ui){r=8+v1/2+v3/3+sun/4;g=12+v2/3+v3/5+sun/3;b=27+v1/2+v2/2+v3/4+sun/2;}
  else{r=237-cap(v1/3+v2/5,74);g=243-cap(v1/5+v2/6,55);b=255-cap(v1/15+v3/16,20);}
  int px=x*(int)fb_w/800,py=fb_y(y);
  physical_box(px,py,(x+4)*(int)fb_w/800-px,fb_y(y+4)-py,
               hexcolor((cap(r,255)<<16)|(cap(g,255)<<8)|cap(b,255)));
 }
}
static unsigned bg(unsigned light,unsigned dark){return dark_ui?dark:light;}
static unsigned icon_color(int i){
 static const unsigned colors[]={0x865bfa,0xf6c16e,0x65d6fa,0x9b8bee,0x6ebcfc,0xef8cd0,0x70ddba};
 return colors[i];
}
static void mark(int x,int y,int scale){
 for(int j=0;j<18*scale;j++){
  int w=j*8/18;
  panel(x,y+j,4*scale,1,0xaa7afb);
  panel(x+4*scale+w,y+j,4*scale,1,0x957dfb);
  panel(x+15*scale,y+j,4*scale,1,0x75d9ff);
 }
}
static int find_name(const char *name){
 if(!qlen)return 1;
 for(unsigned a=0;name[a];a++){
  unsigned j=0;
  while(j<qlen&&name[a+j]){
   char n=name[a+j];if(n>='A'&&n<='Z')n=(char)(n+32);
   if(n!=query[j])break;
   j++;
  }
  if(j==qlen)return 1;
 }
 return 0;
}
#define APP_X(i) (236+109*(((i)-1)%4))
#define APP_Y(i) (224+99*(((i)-1)/4))
#define DOCK_X(i) (209+56*(i))
static const char *const tile_glyph[]={"N","F",">","S","E","/","+"};
static void app_badge(int x,int y,int i,int small){
 int size=small?28:35;
 round_panel(x,y,size,size,8,icon_color(i));
 /* Dark lettering stays readable on all the light icon chips. */
 uint8_t before=dark_ui;dark_ui=0;
 word(x+(small?9:12),y+(small?7:10),tile_glyph[i],WHITE,2);
 dark_ui=before;
}
static void welcome_screen(void){
 const unsigned chrome=bg(0xeaf1ff,0x1d2441),edge=bg(0xb2c7f1,0x52648d),surface=bg(0xf7faff,0x171f38);
 round_panel(81,88,638,411,17,bg(0xaabfe8,0x11162b));
 card(75,81,638,411,16,edge,surface);
 round_panel(77,83,634,73,14,chrome);
 panel(77,129,634,27,chrome);
 mark(99,101,2);
 word(148,104,"Nova OS",WHITE,3);
 word(149,133,"APPLICATION LAUNCHER",MUTED,1);
 card(350,103,338,36,10,edge,bg(0xffffff,0x253251));
 word(364,117,query[0]?query:search_on?"TYPE AN APP NAME":"Search apps / press Tab",query[0]?WHITE:MUTED,1);
 panel(77,157,147,320,chrome);
 panel(224,156,1,324,edge);
 word(94,179,"LIBRARY",MUTED,1);
 card(89,200,119,34,7,edge,bg(0xd8e5ff,0x323e64));
 word(101,213,"Built-in apps",WHITE,1);
 word(95,273,"RECENT APP",MUTED,1);
 if(recent){
  card(89,294,119,38,8,edge,bg(0xe2ecff,0x2d3958));
  word(101,310,nav_label[recent],WHITE,1);
 }else word(95,307,"None this boot",MUTED,1);
 word(95,405,"RAM SESSION",CYAN,1);
 word(95,425,"No disk changes",MUTED,1);
 word(243,175,qlen?"SEARCH RESULTS":"PINNED APPS",WHITE,2);
 unsigned matches=0;
 for(int i=1;i<=6;i++){
  if(!find_name(nav_label[i]))continue;
  int x=APP_X(i),y=APP_Y(i);matches++;
  card(x,y,96,85,10,edge,chrome);
  app_badge(x+12,y+10,i,0);
  word(x+64,y+16,nav_key[i],MUTED,1);
  word(x+10,y+62,nav_label[i],WHITE,1);
 }
 if(!matches)word(246,221,"NO BUILT-IN APPS MATCH.",MUTED,1);
 word(243,453,"F10 CLOSES APPS. F9 SWITCHES THEME.",MUTED,1);
}
static void desktop_shortcuts(void){
 static const int shortcuts[]={1,2,3};
 for(int j=0;j<3;j++){
  int y=56+92*j,i=shortcuts[j];
  app_badge(23,y,i,0);
  card(5,y+43,65,20,5,bg(0xc5d9f4,0x6783ac),bg(0xf1f7ff,0x253559));
  word(12,y+49,nav_label[i],WHITE,1);
 }
 if(launcher_open)return;
 card(539,65,219,86,10,bg(0xc5d9f4,0x6783ac),bg(0xf1f7ff,0x253559));
 word(554,82,"NOVA OS",WHITE,3);
 word(554,117,fb_w==3840?"3840 X 2160 / 32 BIT":"800 X 600 / 32 BIT",MUTED,1);
}
static void floating_panel(void){
 const unsigned edge=bg(0xb2c7f1,0x52648d),body=bg(0xf5f8fc,0x202b4a);
 round_panel(15,543,770,48,14,bg(0x708da9,0x151c31));
 card(12,539,775,48,14,edge,body);
 card(24,548,85,29,6,edge,bg(0xe0edff,0x344566));
 word(37,558,launcher_open?"Close":"Apps",WHITE,2);
 for(int i=1;i<=6;i++){
  int x=127+44*(i-1);
  app_badge(x,547,i,1);
  if(active==i)round_panel(x+8,578,12,2,1,icon_color(i));
 }
 panel(399,548,1,30,edge);
 word(414,557,active?nav_label[active]:"Desktop",MUTED,1);
 card(555,548,91,29,6,edge,body);
 word(569,559,"Show desktop",TEXT,1);
 card(654,548,119,29,6,edge,body);
 word(666,559,dark_ui?"Light theme / F9":"Dark theme / F9",TEXT,1);
}
static void wide_draw(void){
 render_x=0;skin_app=0;
 wallpaper();
 if(active==DESK)desktop_shortcuts();
 else{
 skin_app=1;render_x=WORK_X;
 if(active==FILES){
  wide_window("FILES");
  panel(65,127,163,342,0xe9efff);panel(228,127,1,342,0x476675);
  word(85,148,"LOCATIONS",MUTED,1);card(78,177,137,37,7,0x436875,0xd7e4ff);
  word(90,190,"IMAGE",accent,2);word(87,225,"READ-ONLY",MUTED,1);
  word(254,149,"IMAGE DOCUMENTS",WHITE,2);
  if(viewing){
   word(255,206,files[selection].name,accent,2);
   word(255,261,files[selection].first,TEXT,2);word(255,288,files[selection].second,TEXT,2);
   word(255,439,"BACKSPACE TO RETURN",MUTED,1);
  }else{
   for(unsigned i=0;i<3;i++){
    int x=252+(int)i*150;
    card(x,200,136,112,10,i==selection?0x7e9dda:0x364f60,i==selection?0xc8dcff:0xf0f5ff);
    file_icon(x+51,219,i==selection);
    word(x+10,268,files[i].name,i==selection?accent:TEXT,1);
   }
   word(254,439,"ARROWS OR 1-3 SELECT. ENTER OPENS.",MUTED,1);
  }
 }else if(active==TERM){
  wide_window("TERMINAL");
  card(82,142,628,321,12,0x395969,0xf0f4ff);
  word(104,165,"NOVA SHELL",accent,2);
  word(104,212,"HELP  LS  INFO  CLEAR",MUTED,2);
  word(104,284,response,TEXT,2);
  word(104,344,">",accent,2);word(128,344,edit,WHITE,2);
  panel(128+used*12,362,9,2,0x5bd9dd);
 }else if(active==EDITOR){editor_draw();
 }else if(active==SKETCH){sketch_draw();
 }else if(active==CALC){calc_draw();
 }else{
  wide_window("SETTINGS");
  panel(65,127,166,342,0xe9efff);card(78,146,140,41,8,0x44717e,0xd8e5ff);
  word(91,162,"APPEARANCE",accent,1);
  word(252,149,"ACCENT COLOR",WHITE,2);
  card(254,204,202,77,10,0x436776,0xe1eafe);card(469,204,202,77,10,0x436776,0xe1eafe);
  panel(270,226,24,24,0x37d6df);panel(485,226,24,24,0xbaa2ef);
  word(305,232,"1 CYAN",TEXT,2);word(521,232,"2 VIOLET",TEXT,2);
  word(254,441,"CHANGES APPLY UNTIL NEXT BOOT.",MUTED,1);
 }
 }
 render_x=0;skin_app=0;if(launcher_open)welcome_screen();floating_panel();
}
static void draw(void){
 if(linear){wide_draw();return;}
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
 [44]='z',[45]='x',[46]='c',[47]='v',[48]='b',[49]='n',[50]='m',[51]=',',[52]='.',[53]='/',[57]=' '
};
static void key(uint8_t scan, uint8_t extra){
 if(linear&&!extra&&scan==68){launcher_open^=1;search_on=0;qlen=0;query[0]=0;draw();return;}
 if(linear&&!extra&&scan==67){dark_ui^=1;serial_msg(dark_ui?"theme: dark\n":"theme: light\n");draw();return;}
 if(linear&&launcher_open&&!extra){
  if(scan==15){search_on^=1;draw();return;}
  if(scan==1&&(qlen||search_on)){qlen=0;query[0]=0;search_on=0;}
  if(search_on&&scan<sizeof(keys)){
   char c=keys[scan];
   if(c=='\b'&&qlen){query[--qlen]=0;draw();return;}
   if(c=='\n'){
    for(int i=1;i<=6;i++)if(find_name(nav_label[i])){key(nav_scan[i],0);return;}
    return;
   }
   if((c>='a'&&c<='z')||c==' '){
    if(qlen<sizeof(query)-1){query[qlen++]=c;query[qlen]=0;}draw();return;
   }
  }
 }

 if(linear&&!extra&&scan==1&&launcher_open){launcher_open=0;draw();return;}
 if(!extra&&scan==1){active=DESK;viewing=0;serial_msg("desktop: home\n");draw();return;}
 if(!extra&&scan>=59&&scan<=(linear?63:61)){
  active=(uint8_t)(scan-58);launcher_open=0;recent=active;viewing=0;clear_armed=0;
  serial_msg(active==FILES?"desktop: files\n":active==TERM?"desktop: terminal\n":active==EDITOR?"desktop: editor\n":active==SKETCH?"desktop: sketch\n":"desktop: settings\n");
  draw();return;
 }
 if(linear&&!extra&&scan==66){active=CALC;launcher_open=0;recent=active;viewing=0;clear_armed=0;serial_msg("desktop: calculator\n");draw();return;}
 char c=(!extra&&scan<sizeof(keys))?keys[scan]:0;
 if(active==CALC){
  if(!extra&&scan==13)c=shift_down?'+':'=';
  else if(!extra&&scan==9&&shift_down)c='*';
  calc_input(c);return;
 }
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
 }else if(active==EDITOR){
  if(!extra&&scan==64)editor_capture();
  else if(!extra&&scan==65)editor_recover();
  else if(extra&&(scan==75||scan==77))nova_move(&note,scan==75?-1:1);
  else if(c=='\b')note_changed|=(uint8_t)nova_backspace(&note);
  else if(c=='\n'||c>=32){
   if(shift_down&&c>='a'&&c<='z')c=(char)(c-'a'+'A');
   note_changed|=(uint8_t)nova_insert(&note,(unsigned char)c);
  }else return;
 }else if(active==SKETCH&&c>='1'&&c<='3'){
  paint_color=(uint8_t)(c-'0');clear_armed=0;
 }else return;
 draw();
}
static void vbe_put(uint16_t idx,uint16_t value){
 __asm__ volatile("outw %0,%1"::"a"(idx),"Nd"((uint16_t)0x1ce));
 __asm__ volatile("outw %0,%1"::"a"(value),"Nd"((uint16_t)0x1cf));
}
static uint16_t vbe_get(uint16_t idx){
 uint16_t v;
 __asm__ volatile("outw %0,%1"::"a"(idx),"Nd"((uint16_t)0x1ce));
 __asm__ volatile("inw %1,%0":"=a"(v):"Nd"((uint16_t)0x1cf));
 return v;
}
static int try_4k(unsigned base){
 enum { W=3840,H=2160 };
 const uint16_t id=vbe_get(0),prev=vbe_get(4);
 if(id<0xb0c4||id>0xb0c5||(prev&0x41)!=0x41||vbe_get(10)<(W*H*4u+65535u)/65536u||
    base>UINT32_MAX-W*H*4u||vbe_get(1)!=800||vbe_get(2)!=600||vbe_get(3)!=32)return 0;
 vbe_put(4,prev|2u);
 const uint16_t max_x=vbe_get(1),max_y=vbe_get(2),max_bpp=vbe_get(3);
 vbe_put(4,prev);
 if(max_x<W||max_y<H||max_bpp<32)return 0;
 vbe_put(4,0);vbe_put(1,W);vbe_put(2,H);vbe_put(3,32);vbe_put(4,0x41);
 vbe_put(6,W);vbe_put(8,0);vbe_put(9,0);
 if(vbe_get(1)==W&&vbe_get(2)==H&&vbe_get(3)==32&&vbe_get(6)==W&&vbe_get(7)>=H&&(vbe_get(4)&0x41)==0x41){
  fb_w=W;fb_h=H;linestride=W;return 1;
 }
 vbe_put(4,0);vbe_put(1,800);vbe_put(2,600);vbe_put(3,32);vbe_put(4,prev);
 return vbe_get(1)==800&&vbe_get(2)==600&&vbe_get(3)==32&&vbe_get(6)==linestride?0:-1;
}
static int open_linear(void){
 const volatile uint8_t *i=(const volatile uint8_t*)0x6000;
 unsigned width=i[18]+(unsigned)i[19]*256,height=i[20]+(unsigned)i[21]*256;
 unsigned pitch=i[16]+(unsigned)i[17]*256;
 unsigned base=i[40]+(unsigned)i[41]*256+(unsigned)i[42]*65536+(unsigned)i[43]*16777216;
 if(width!=800||height!=600||i[25]!=32||base<1048576||(base&3)||pitch<3200||pitch>16384||(pitch&3)||base>UINT32_MAX-pitch*height||
   i[31]!=8||i[33]!=8||i[35]!=8||i[32]>24||i[34]>24||i[36]>24||
   i[32]==i[34]||i[32]==i[36]||i[34]==i[36]||(i[32]&7)||(i[34]&7)||(i[36]&7)) return 0;
 redshift=i[32];greenshift=i[34];blueshift=i[36];
 linestride=pitch/4;linear=(volatile uint32_t*)(uintptr_t)base;return try_4k(base)>=0;
}
static int mouse_x=400, mouse_y=300, previous_buttons;
static uint8_t mouse_live,mouse_n,mouse_packet[3];
static uint8_t cursor_painted;
static uint32_t cursor_save[11*16];
static void cursor_clear(void){
 if(!cursor_painted)return;
 for(int y=0;y<16;y++)for(int x=0;x<11;x++)
  if(mouse_x+x<800&&mouse_y+y<600)
   linear[(unsigned)(fb_y(mouse_y)+y)*linestride+fb_x(mouse_x)+x]=cursor_save[y*11+x];
 cursor_painted=0;
}
static void cursor_paint(void){
 if(!linear||!mouse_live)return;
 for(int y=0;y<16;y++)for(int x=0;x<11;x++){
  if(mouse_x+x>=800||mouse_y+y>=600)continue;
  volatile uint32_t *p=&linear[(unsigned)(fb_y(mouse_y)+y)*linestride+fb_x(mouse_x)+x];
  cursor_save[y*11+x]=*p;
  if(x==0 || (y<=12&&x==y/2) || (x>1&&x<5&&y>10&&y<15))*p=hexcolor(0x020811);
  else if(y<=11&&x<y/2)*p=hexcolor(0xecfbff);
 }
 cursor_painted=1;
}
static int input_ready(void){
 for(unsigned i=0;i<70000;i++)if(!(read_port(0x64)&2))return 1;
 return 0;
}
static void mouse_init(void){
 if(!linear||!input_ready())return;
 port(0x64,0xa8);
 if(!input_ready())return;
 port(0x64,0xd4);
 if(!input_ready())return;
 port(0x60,0xf4);
 for(unsigned i=0;i<150000;i++){
  unsigned s=read_port(0x64);
  if((s&0x21)==0x21&&read_port(0x60)==0xfa){
   mouse_live=1;
   serial_msg("desktop: mouse ready\n");return;
  }
 }
}
static void draw_cursor_frame(void){cursor_painted=0;draw();cursor_paint();}
static int inside(int left,int top,int width,int height){
 return mouse_x>=left&&mouse_x<left+width&&mouse_y>=top&&mouse_y<top+height;
}
static int inside_work(int left,int top,int width,int height){
 return inside(left+WORK_X,top,width,height);
}
static void click_point(void){
 if(inside(24,548,85,29)){key(68,0);return;}
 if(inside(654,548,119,29)){key(67,0);return;}
 if(inside(555,548,91,29)){launcher_open=0;key(1,0);return;}
 for(int i=1;i<=6;i++)if(inside(122+44*(i-1),543,40,37)){key(nav_scan[i],0);return;}
 if(launcher_open){
  if(inside(350,103,338,36)){search_on=1;draw();return;}
  if(inside(89,200,119,34)){query[0]=0;qlen=0;search_on=0;draw();return;}
  if(recent&&inside(89,294,119,38)){key(nav_scan[recent],0);return;}
  for(int i=1;i<=6;i++)if(find_name(nav_label[i])&&inside(APP_X(i),APP_Y(i),96,85)){key(nav_scan[i],0);return;}
  if(!inside(75,81,638,411))key(68,0);
  return;
 }
 if(active==DESK)for(int i=1;i<=3;i++)if(inside(5,56+92*(i-1),65,64)){key(nav_scan[i],0);return;}
 if(active!=DESK&&inside_work(641,83,85,39)){key(1,0);return;}
 if(active==CALC){
  for(int i=0;i<16;i++)if(inside_work(147+(i%4)*124,231+(i/4)*47,109,38)){calc_input(calc_keys[i]);return;}
 }

 if(active==EDITOR){
  if(inside_work(415,151,131,30)){key(64,0);return;}
  if(inside_work(557,151,135,30)){key(65,0);return;}
 }
 if(active==SKETCH){
  for(int i=0;i<3;i++) if(inside_work(83,166+i*44,126,37)){key((uint8_t)(2+i),0);return;}
  if(inside_work(83,332,126,38)){
   if(clear_armed){
    for(int y=0;y<NOVA_CANVAS_H;y++)for(int x=0;x<NOVA_CANVAS_W;x++)sketch.pixels[y][x]=0;
    clear_armed=0;serial_msg("sketch: cleared\n");
   }else clear_armed=1;
   draw();return;
  }
  if(clear_armed){clear_armed=0;draw();}
 }
 if(active==FILES&&!viewing){
  for(unsigned i=0;i<3;i++)if(inside_work(252+150*(int)i,200,136,112)){
   selection=(uint8_t)i;key(28,0);return;
  }
 }else if(active==FILES&&viewing&&inside_work(247,421,430,49)){key(14,0);return;}
 else if(active==PREF){
  if(inside_work(254,204,202,77))key(2,0);
  if(inside_work(469,204,202,77))key(3,0);
 }
}
static int clamp_axis(int v,int last){if(v<0)return 0;if(v>last)return last;return v;}
static void mouse_byte(uint8_t b){
 if(!mouse_live)return;
 if(!mouse_n&&!(b&8))return;
 mouse_packet[mouse_n++]=b;
 if(mouse_n<3)return;
 mouse_n=0;
 unsigned h=mouse_packet[0];
 if(h&0xc0)return;
 cursor_clear();
 int dx=(int)mouse_packet[1]-((h&0x10)?256:0);
 int dy=(int)mouse_packet[2]-((h&0x20)?256:0);
 int ox=mouse_x,oy=mouse_y;
 mouse_x=clamp_axis(mouse_x+dx,799);mouse_y=clamp_axis(mouse_y-dy,599);
 if(active==SKETCH&&!launcher_open&&(h&1)&&inside_work(CANVAS_X,CANVAS_Y,NOVA_CANVAS_W*CANVAS_SCALE,NOVA_CANVAS_H*CANVAS_SCALE)){
  int px=(mouse_x-CANVAS_X-WORK_X)/CANVAS_SCALE,py=(mouse_y-CANVAS_Y)/CANVAS_SCALE;
  int sx=px,sy=py;
  if(previous_buttons&&ox>=CANVAS_X+WORK_X&&ox<CANVAS_X+WORK_X+NOVA_CANVAS_W*CANVAS_SCALE&&oy>=CANVAS_Y&&oy<CANVAS_Y+NOVA_CANVAS_H*CANVAS_SCALE){sx=(ox-CANVAS_X-WORK_X)/CANVAS_SCALE;sy=(oy-CANVAS_Y)/CANVAS_SCALE;}
  if(nova_draw_stroke(&sketch,sx,sy,px,py,paint_color)){
   render_x=WORK_X;skin_app=1;sketch_surface();render_x=0;skin_app=0;
   if(!previous_buttons)serial_msg("sketch: stroke started\n");
  }
 }
 if((h&1)&&!previous_buttons){click_point();cursor_painted=0;}
 previous_buttons=h&1;
 cursor_paint();
}
void nova_desktop(unsigned int mode){
 uint8_t extra=0;
 if(mode==2){
  if(open_linear())serial_msg(fb_w==3840?"Nova OS VBE 3840x2160 ready\n":"Nova OS VBE 800x600 ready\n");
  else {serial_msg("Nova OS VBE mode information rejected\n");return;}
 }else palette();
 mouse_init();draw_cursor_frame();serial_msg("Nova OS native desktop ready\n");
 for(;;){
  unsigned s=read_port(0x64);
  if(!(s&1)){__asm__ volatile("pause");continue;}
  uint8_t v=read_port(0x60);
  if(s&0x20){mouse_byte(v);continue;}
  if(v==0xe0){extra=1;continue;}
  if(!extra&&((v&0x7f)==42||(v&0x7f)==54)){shift_down=(uint8_t)(!(v&0x80));continue;}
  if(!(v&0x80)){cursor_clear();key(v,extra);cursor_paint();}
  extra=0;
 }
}
