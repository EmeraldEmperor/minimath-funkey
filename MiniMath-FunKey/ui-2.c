#include <SDL/SDL.h>
#include <stdio.h>
#include <string.h>
#include "engine.h"
#include "font.h"
static SDL_Surface *screen, *display;
static unsigned int presses;
/* Learn the actual SDL key identities instead of assuming a PC keyboard. */
enum {C_UP,C_DOWN,C_LEFT,C_RIGHT,C_A,C_B,C_START,C_COUNT};
static const char *control_names[C_COUNT]={"UP","DOWN","LEFT","RIGHT","A","B","START"};
static unsigned int controls[C_COUNT], pending;
static int setup_step, waiting_release, duplicate;
static unsigned int last_sym, last_scan;
static unsigned int identity(SDL_keysym k){return ((unsigned int)k.scancode<<16)|((unsigned int)k.sym&65535u);}
static int find_control(unsigned int id){for(int i=0;i<setup_step;i++)if(controls[i]==id)return i;return -1;}

static Uint32 bg,panel,white,mint,dim,blue;
static void rect(int x,int y,int w,int h,Uint32 c){SDL_Rect r={(Sint16)x,(Sint16)y,(Uint16)w,(Uint16)h};SDL_FillRect(screen,&r,c);}
static void text(int x,int y,const char *s,Uint32 color){for(;*s && x<235;s++,x+=7){unsigned char c=*s;if(c<32||c>126)c='?';for(int a=0;a<14;a++)for(int b=0;b<7;b++)if(glyph[c-32][a]&(1<<b))rect(x+b,y+a,1,1,color);}}
static const char *keys[3][36]={
{"1","2","3","4","5","6","7","8","9","0","+","-","*","/","^","=","(",")","sin(","cos(","tan(","sqrt(","pi","x","[","]",",",".","a","b","c","n","space","DEL","ABC","SEND"},
{"a","b","c","d","e","f","g","h","i","j","k","l","m","n","o","p","q","r","s","t","u","v","w","x","y","z"," ","=","(",")","?",",","space","DEL","CMD","SEND"},
{"solve ","find ","all solutions"," on "," from "," to "," for ","let ","no decimals","use radians","use degrees","help","[0,2*pi)","[0,360)","simplify ","evaluate ","show steps","clear variables","ln(","exp(","abs(","sin(","cos(","tan(","^2","sqrt(","pi","x","a","b","c","n","space","DEL","123","SEND"}};
static const char *labels[3][36]={
{"1","2","3","4","5","6","7","8","9","0","+","-","*","/","^","=","(",")","sin","cos","tan","sqrt","pi","x","[","]",",",".","a","b","c","n","SPC","DEL","ABC","SEND"},
{"a","b","c","d","e","f","g","h","i","j","k","l","m","n","o","p","q","r","s","t","u","v","w","x","y","z","SPC","=","(",")","?",",","SPC","DEL","CMD","SEND"},
{"solve","find","all","on","from","to","for","let","exact","rad","deg","help","0-2pi","0-360","simp","eval","steps","clear","ln","exp","abs","sin","cos","tan","^2","sqrt","pi","x","a","b","c","n","SPC","DEL","123","SEND"}};
static char input[512],lines[256][33];static int roles[256],nlines,scroll,page,sel,reading;
static void line(const char *s,int len,int role){if(nlines==256){memmove(lines,lines+1,255*sizeof(lines[0]));memmove(roles,roles+1,255*sizeof(roles[0]));nlines--;}if(len>31)len=31;memcpy(lines[nlines],s,len);lines[nlines][len]=0;roles[nlines++]=role;}
static void wrap(const char *s,int role){while(*s){int n=0;while(s[n]&&s[n]!='\n'&&n<31)n++;int k=n;if(n==31&&s[n]&&s[n]!='\n'){for(int j=n-1;j>8;j--)if(s[j]==' '){k=j;break;}}line(s,k,role);s+=k;if(*s=='\n'||*s==' ')s++;}}
static void send(void){if(!*input)return;char result[2048];line("YOU",3,1);wrap(input,0);line("MINIMATH",8,2);answer(input,result,sizeof(result));wrap(result,0);line("",0,0);input[0]=0;reading=1;scroll=nlines>14?nlines-14:0;}
static void draw(void){
    if(setup_step<C_COUNT){
        char msg[40];
        rect(0,0,240,240,bg); rect(0,0,240,22,panel);
        text(8,3,"MiniMath | button setup",mint);
        snprintf(msg,sizeof(msg),"Button %d of %d",setup_step+1,C_COUNT); text(8,36,msg,white);
        snprintf(msg,sizeof(msg),"Press %s",control_names[setup_step]);
        rect(8,63,224,28,panel);text(16,70,msg,mint);
        text(8,106,waiting_release?"Now release the button.":"Tap once, then release.",white);
        text(8,128,duplicate?"Already used. Try again.":"Use the physical buttons.",dim);
        snprintf(msg,sizeof(msg),"K:%u  sym:%u scan:%u",presses,last_sym,last_scan);text(8,156,msg,dim);
        text(8,185,"Setup runs each launch.",dim);
        text(8,207,"No keyboard needed.",dim);
        SDL_BlitSurface(screen,NULL,display,NULL);SDL_UpdateRect(display,0,0,0,0);return;
    }
    rect(0,0,240,240,bg);rect(0,0,240,21,panel);text(8,3,"MiniMath | offline",mint);int rows=reading?14:5;int top=reading?scroll:(nlines>rows?nlines-rows:0);for(int i=0;i<rows&&top+i<nlines;i++)text(8,23+i*14,lines[top+i],roles[top+i]==1?blue:roles[top+i]==2?mint:white);if(reading){rect(0,220,240,20,panel);text(5,222,"UP/DN scroll  A: new  B:edit",dim);}else{rect(3,96,234,23,panel);int n=strlen(input);text(7,100,n>31?input+n-31:input,white);if(!n)text(7,100,"Ask a math question...",dim);for(int i=0;i<36;i++){int x=2+(i%6)*40,y=121+(i/6)*17;rect(x,y,38,16,i==sel?mint:panel);int len=strlen(labels[page][i]);text(x+(38-len*7)/2,y+1,labels[page][i],i==sel?bg:white);}text(5,224,"A:select B:del START:send",dim);}char status[20]; snprintf(status,sizeof(status),"K:%u",presses); rect(184,0,56,21,panel); text(185,3,status,mint); SDL_BlitSurface(screen,NULL,display,NULL); SDL_UpdateRect(display,0,0,0,0);}
static void select_key(void){if(sel==33){size_t n=strlen(input);if(n)input[n-1]=0;}else if(sel==34){page=(page+1)%3;}else if(sel==35)send();else{const char *k=sel==32?" ":keys[page][sel];if(strlen(input)+strlen(k)<sizeof(input))strcat(input,k);}}
int main(void){
    if(SDL_Init(SDL_INIT_VIDEO)<0)return 1;
    display=SDL_SetVideoMode(240,240,32,SDL_SWSURFACE|SDL_FULLSCREEN);
    if(!display)display=SDL_SetVideoMode(240,240,16,SDL_SWSURFACE|SDL_FULLSCREEN);
    if(!display){SDL_Quit();return 1;}
    screen=SDL_CreateRGBSurface(SDL_SWSURFACE,240,240,display->format->BitsPerPixel,display->format->Rmask,display->format->Gmask,display->format->Bmask,0);
    if(!screen){SDL_Quit();return 1;}
    SDL_ShowCursor(0);
    SDL_EnableKeyRepeat(0,0);
    bg=SDL_MapRGB(screen->format,18,24,28);
    panel=SDL_MapRGB(screen->format,43,53,60);
    white=SDL_MapRGB(screen->format,240,244,246);
    mint=SDL_MapRGB(screen->format,129,226,188);
    dim=SDL_MapRGB(screen->format,184,198,204);
    blue=SDL_MapRGB(screen->format,150,198,255);
    line("MINIMATH v0.3",13,2);
    wrap("Ask a math question. Select CMD for phrases; help for examples.",0);
    int run=1,dirty=1;
    while(run){
        SDL_Event ev;
        while(SDL_PollEvent(&ev)){
            if(ev.type==SDL_QUIT){run=0;break;}
            if(ev.type==SDL_VIDEOEXPOSE){dirty=1;continue;}
            if(ev.type!=SDL_KEYDOWN && ev.type!=SDL_KEYUP)continue;
            unsigned int id=identity(ev.key.keysym);
            if(setup_step<C_COUNT){
                dirty=1;
                if(ev.type==SDL_KEYDOWN){
                    presses++; last_sym=(unsigned int)ev.key.keysym.sym;
                    last_scan=ev.key.keysym.scancode;
                    if(!waiting_release){
                        if(find_control(id)>=0 || id==0){duplicate=1;continue;}
                        pending=id; waiting_release=1;duplicate=0;
                    }
                }else if(waiting_release && pending==id){
                    controls[setup_step++]=pending;waiting_release=0;duplicate=0;
                    if(setup_step==C_COUNT)SDL_EnableKeyRepeat(350,110);
                }
                continue;
            }
            if(ev.type!=SDL_KEYDOWN)continue;
            presses++;dirty=1;
            int k=find_control(id);
            if(k<0)continue;
            if(reading){
                if(k==C_UP&&scroll>0)scroll--;
                else if(k==C_DOWN&&scroll<nlines-14)scroll++;
                else if(k==C_A||k==C_B||k==C_START)reading=0;
            }else{
                if(k==C_LEFT)sel=(sel/6)*6+(sel+5)%6;
                else if(k==C_RIGHT)sel=(sel/6)*6+(sel+1)%6;
                else if(k==C_UP)sel=(sel+30)%36;
                else if(k==C_DOWN)sel=(sel+6)%36;
                else if(k==C_A)select_key();
                else if(k==C_B){size_t n=strlen(input);if(n)input[n-1]=0;}
                else if(k==C_START)send();
            }
        }
        if(run&&dirty){draw();dirty=0;}
        SDL_Delay(20);
    }
    SDL_FreeSurface(screen);
    SDL_Quit();
    return 0;
}
