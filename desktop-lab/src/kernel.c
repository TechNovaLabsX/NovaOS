/* Original NovaOS i386 kernel. No hosted C runtime. */
#include "desktop.h"
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
enum { WIDTH=80, HEIGHT=25, UART=0x3f8 };
static volatile u16 *const vga=(volatile u16*)0xb8000;
static u32 cursor;
static void out(u16 port,u8 value){__asm__ volatile("outb %0,%1"::"a"(value),"Nd"(port));}
static u8 in(u16 port){u8 value;__asm__ volatile("inb %1,%0":"=a"(value):"Nd"(port));return value;}
static void serial_init(void){
 out(UART+1,0);out(UART+3,0x80);out(UART,1);out(UART+1,0);
 out(UART+3,3);out(UART+2,0xc7);out(UART+4,0x0b);
}
static void serial(char c){for(u32 i=0;i<6000;i++){if(in(UART+5)&0x20){out(UART,(u8)c);return;}}}
static void clear(void){for(u32 i=0;i<WIDTH*HEIGHT;i++)vga[i]=0x0720;cursor=0;}
static void scroll(void){
 if(cursor<WIDTH*HEIGHT)return;
 for(u32 i=0;i<WIDTH*(HEIGHT-1);i++)vga[i]=vga[i+WIDTH];
 for(u32 i=WIDTH*(HEIGHT-1);i<WIDTH*HEIGHT;i++)vga[i]=0x0720;
 cursor=WIDTH*(HEIGHT-1);
}
static void put(char c){
 if(c=='\n'){serial('\r');serial('\n');cursor=(cursor/WIDTH+1)*WIDTH;}
 else if(c=='\b'){if(cursor%WIDTH){serial('\b');serial(' ');serial('\b');vga[--cursor]=0x0720;}}
 else {serial(c);vga[cursor++]=0x0700|(u8)c;}
 scroll();
}
static void say(const char *s){while(*s)put(*s++);}
static int equals(const char *a,const char *b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
static const char keys[58]={
 [2]='1',[3]='2',[4]='3',[5]='4',[6]='5',[7]='6',[8]='7',[9]='8',[10]='9',[11]='0',
 [12]='-',[14]='\b',[16]='q',[17]='w',[18]='e',[19]='r',[20]='t',[21]='y',[22]='u',[23]='i',[24]='o',[25]='p',
 [28]='\n',[30]='a',[31]='s',[32]='d',[33]='f',[34]='g',[35]='h',[36]='j',[37]='k',[38]='l',
 [44]='z',[45]='x',[46]='c',[47]='v',[48]='b',[49]='n',[50]='m',[57]=' '
};
static char input(void){
 static u8 extended;
 if(in(UART+5)&1){
  u8 c=in(UART);
  if(c==13||c==10)return '\n';
  if(c==8||c==127)return '\b';
  if(c>=32&&c<=126)return (char)c;
 }
 if(in(0x64)&1){
  u8 c=in(0x60);
  if(c==0xe0){extended=1;return 0;}
  if(extended){extended=0;return 0;}
  if(c<sizeof(keys))return keys[c];
 }
 __asm__ volatile("pause");
 return 0;
}
static void command(const char *s){
 if(equals(s,"help"))say("help  info  files  clear\n");
 else if(equals(s,"info"))say("i386 protected-mode kernel. VGA/PS-2 and serial demo.\n");
 else if(equals(s,"files"))say("No filesystem support in this milestone.\n");
 else if(equals(s,"clear"))clear();
 else if(*s)say("Unknown command. Try help.\n");
}
static void boot_wordmark(void){
 /* Seven five-cell-wide glyphs, drawn directly as VGA blocks. */
 static const u8 title[7][7]={
  {17,25,25,21,19,19,17},{0,0,14,17,17,17,14},{0,0,17,17,17,10,4},
  {0,0,14,1,15,17,15},{0,0,0,0,0,0,0},{14,17,17,17,17,17,14},{15,16,16,14,1,1,30}
 };
 static const char credit[]="Developed by E Hemanathan";
 static const char serial_title[]="Nova OS 32-bit\r\n";
 for(u32 y=0;y<7;y++)for(u32 letter=0;letter<7;letter++)for(u32 x=0;x<5;x++)
  if(title[letter][y]&(16U>>x))vga[(y+1)*WIDTH+19+letter*6+x]=0x0bdb;
 for(u32 i=0;serial_title[i];i++)serial(serial_title[i]);
 cursor=9*WIDTH+(WIDTH-(sizeof(credit)-1))/2;
 say(credit);
 put('\n');put('\n');
}
void kernel_main(unsigned int graphics){
 char line[48];u32 length=0;
 serial_init();
 if(graphics){nova_desktop(graphics);return;}
 clear();boot_wordmark();
 say("Experimental boot console. Type help.\n\n> ");
 for(;;){
  char c=input();
  if(c=='\n'){put(c);line[length]='\0';command(line);length=0;say("> ");}
  else if(c=='\b'&&length){length--;put(c);}
  else if(c>=32&&c<=126&&length+1<sizeof(line)){line[length++]=c;put(c);}
 }
}
