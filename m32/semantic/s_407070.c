/* Imported semantic C from tfe-decomp-work/probes/screen_407070/BEST_DRAFT.c */
/* PORT NOTES: 0x407070 camera/view update; __fastcall(self=ecx, mode=dx), FPO frame 0x74. */
#include <stdlib.h>
#pragma intrinsic(abs)
typedef unsigned char u8; typedef unsigned short u16; typedef unsigned int u32;
typedef short s16; typedef int s32;
typedef struct Src407070 {
  s16 f0,f2,f4,f6,f8,fa,fc;
  u8 p0e[0x110-0xe];
  s32 f110;
  u8 p114[0x148-0x114];
  struct Obj407070 *f148;
  u8 p14c[0x154-0x14c];
  u16 flags154;
  u8 p156[0x172-0x156];
  s16 f172,f174,f176;
} Src407070;
typedef struct Obj407070 {
  u8 p0[0x60];
  void *f60;
  u8 p64[0x200-0x64];
  s32 f200,f204,f208;
  u8 p20c[0x218-0x20c];
  s16 f218;
  u8 p21a[0x21c-0x21a];
  s16 f21c;
  u8 p21e[0x248-0x21e];
  u32 flags248,flags24c;
  u8 p250[0x294-0x250];
  u32 flags294;
  u8 p298[0x2b6-0x298];
  s16 f2b6,f2b8;
  u8 p2ba[0x2bc-0x2ba];
  u16 f2bc,f2be; s16 f2c0;
  u8 p2c2[0x2ec-0x2c2];
  u8 f2ec;
  u8 p2ed[0x2f1-0x2ed];
  u8 f2f1;
  u8 p2f2[0x307-0x2f2];
  u8 f307;
} Obj407070;
typedef struct Scan407070 { u16 id; s16 flags; u8 pad[0x78]; } Scan407070;
typedef struct Entry408 { s16 f0,f2,f4,f6; u8 pad8; u8 flags; } Entry408;
typedef struct Rect { int left,top,right,bottom,unused; } Rect;
extern int g_004c6560,g_004c63b0,g_00a2d880,g_00a2d884,g_00a2d888,g_00a2d890,g_00a2d894,g_00a2d898,g_00a2d8a4;
extern short g_00a371dc; extern u8 g_00a5c7b4; extern int g_00a5c7d8,g_00a5c7dc,g_00a5c7e0;
extern int g_00a692c4,g_00a692c8; extern u32 g_00a692cc; extern int g_00a692d4,g_00a692d8,g_00a692dc;
extern int g_00a692e4,g_00a692e8; extern u32 g_00a692ec; extern int g_00a692f4,g_00a692f8,g_00a692fc;
extern int g_00a69324,g_00a69328,g_00a6932c,g_00a69338;
extern short g_00a6933c,g_00a69344,g_00a69350,g_00a69352,g_00a69354,g_00a69356;
extern u16 g_00a69358; extern int g_00a6935c,g_00a69360,g_00a6a310;
extern Scan407070 g_00a2fc54[]; extern Entry408 g_00a69b40[];
extern int __fastcall fn_45e8a0(void); extern void __fastcall fn_422d10(void); extern void *__fastcall fn_424b60(void*,int,int,int);
extern void __fastcall fn_41ac40(void*,void*); extern short __fastcall fn_41ad00(void*); extern short __fastcall fn_40d010(int); extern short __fastcall fn_40cff0(int);
extern short __fastcall fn_408c70(Rect*,int,int,int,int); extern void __fastcall fn_408700(int,int); extern int __fastcall fn_408b00(int,int,int);
extern void __fastcall fn_43b0f0(int,void*); extern int __fastcall fn_4412f0(void*,int,int,int*); extern int __fastcall fn_441530(int);
extern int __fastcall fn_454410(void*,void*,int,int*); extern void __fastcall fn_40c380(void*,void*,int*); extern int __fastcall fn_41ae40(int);
extern int __fastcall fn_41ae90(int,int); extern int __fastcall fn_4534d0(void*,int); extern void __fastcall fn_458c40(int);

void __fastcall t_407070(Src407070 *self, s16 mode)
{
  Obj407070 *sp30; s16 sp12; s32 sp14,sp18; s32 sp20,sp24,sp28,sp2c;
  s32 sp34,sp38,sp3c,sp48,yaw68; s32 out54[6]; Rect rect64; s32 out74[4]; s32 z;

  sp12=mode; z=0;
  if((self->flags154&0x80u)==0) g_00a5c7e0=fn_45e8a0();
  {
    s32 t=fn_45e8a0();
    g_00a5c7d8=t-g_00a5c7e0;
    g_00a5c7dc=t;
    g_00a5c7e0=t;
  }
  sp30=(Obj407070 *)self->f148;
  {
    s32 old=g_00a6935c;
    g_00a6935c=(s32)(sp30->flags248&0x12080000u);
    if(g_00a6935c!=0&&old==z){
      fn_422d10();
      fn_424b60(sp30,0x19,0x808080,z);
    }
  }
  if(((sp30->flags294&0x1000u)||(sp30->flags248&0x20u)) && !sp30->f2ec) g_00a69356=1;
  else g_00a69356=(s16)z;
  if(self->flags154&0x80u) goto idone;
  sp30->flags248&=0xfff7ffffu;
  g_00a69352=(s16)(sp12==1);
  self->f110=0x200;
  if(g_00a371dc==1||g_00a371dc==2||g_00a371dc==(s16)0x83) fn_41ac40((void *)g_004c6560,self);
  g_00a692c4=sp30->f200>>8;
  g_00a692e4=g_00a692c4;
  g_00a692c8=sp30->f2b6+0x6e;
  g_00a692e8=g_00a692c8;
  g_00a692cc=sp30->f208>>8;
  g_00a692ec=g_00a692cc;
  g_00a692f4=sp30->f200;
  g_00a692f8=sp30->f2b6;
  g_00a69328=g_00a692f8;
  g_00a692fc=sp30->f208;
  g_00a69324=g_00a692f4;
  g_00a6932c=g_00a692fc;
  g_00a69338=z;
  {
    s16 v=(s16)fn_41ad00(sp30);
    g_00a6933c=v;
    g_00a69344=v;
    g_00a6935c=z;
    g_00a69356=(s16)z;
    g_00a69354=(s16)z;
    g_00a69358=1;
    g_00a69350=(s16)z;
    g_00a692d4=0x200;
    g_00a692d8=v>>4;
  }
  self->flags154&=0xfcffu;
idone:
  if(self->flags154&8u){
    self->flags154&=(u16)~8u;
    g_00a692e4=g_00a692c4;
    g_00a692e8=g_00a692c8;
    g_00a692ec=g_00a692cc;
  }
  {
    s16 b10=(s16)(mode==0x10);
    sp18=b10;
    if(mode==8||mode==4||b10) g_00a69354=1;
    else {
      g_00a69354=0;
      if(((u16)sp30->flags24c)&0x4000u) g_00a69354=1;
    }
  }
  if(g_00a69352) g_00a69352=(s16)(mode==1);
  else {
    g_00a69352=0;
    if(mode==1){
      if(g_00a69350){
        g_00a69350=(s16)(g_00a69350-1);
        if(g_00a69350==0) g_00a69352=1;
      }
    } else g_00a69350=5;
  }
  {
    s16 v;
    if(sp30->flags294&0x40u) v=g_00a69344;
    else if(self->flags154&0x4000u) v=self->f172;
    else v=(s16)fn_41ad00(sp30);
    sp14=v;
    g_00a69344=v;
    sp28=(s32)(s16)fn_40d010(v);
    sp24=(s32)(s16)fn_40cff0(v);
  }
  {
    s32 f=(s32)sp30->flags294;
    s32 g=g_004c63b0;
    if(!(f&0x1000000)||!(f&0x10)||g_00a69354){
      if(f&0x40000000) goto set1;
      if(g==z) goto late;
    }
    if(f&0x40000000) goto set1;
    if(g==z) goto mainp;
    g_004c63b0=0;
    if(f&0x1000000){ sp30->flags294|=0x10u; goto mainp; }
    goto late;
  }
set1:
  g_004c63b0=1;
mainp:
  sp34=g_00a69324;
  sp3c=g_00a6932c;
  {
    int i;
    for(i=0;i<0x20;i++){
      if((i[g_00a2fc54].flags&1)&&!(g_00a2fc54[i].flags&0x400)){
        if(sp30->f2f1){ if(sp30->f2be==i[g_00a2fc54].id) goto found; }
        else if(sp30->f2bc==g_00a2fc54[i].id) goto found;
      }
    }
    goto sd;
  found:
    sp34+=(s32)(s16)sp30->f218;
    sp3c-=(s32)(s16)sp30->f21c;
  }
sd:
  if(sp30->f307&&!sp30->f2f1){
    sp34+=(s32)(s16)sp30->f218;
    sp3c-=(s32)(s16)sp30->f21c;
  }
  sp38=(s32)(s16)sp30->f2b8+(s32)(s16)sp30->f2b6;
  g_00a69328=sp38;
  g_00a69324=sp34;
  g_00a6932c=sp3c;
  {
    s32 n=(30*g_00a5c7d8+500)/1000;
    s32 q=(sp34-g_00a692f4)>>2, t=q, i;
    if(n>1){ i=n-1; do{ q>>=2; t+=q; }while(--i); }
    g_00a692f4+=(s16)t;
    q=(sp3c-g_00a692fc)>>2; t=q;
    if(n>1){ n--; do{ q>>=2; t+=q; }while(--n); }
    g_00a692fc+=(s16)t;
  }
  {
    s32 t=0;
    if(self->flags154&0x4000u) t=(s32)(s16)self->f174-0xfa;
    if(sp30->f2f1) t+=(g_00a69352?0xf2:0x10e)+0x64;
    else {
      if(sp18) t+=0xa;
      if(!g_00a69352||g_00a69354||sp12==0||sp12==0xa||sp12==0xb||sp12==6||sp12==7||sp12>=0x29) t+=0xfa;
      else t+=0xc8;
    }
    sp18=t;
    if(sp18>0x352) sp18=0x352;
  }
  {
    s32 y=-(s32)g_00a692c8;
    rect64.left=(-g_00a692f4)>>8;
    rect64.top=y;
    rect64.right=g_00a692fc>>8;
    g_00a69360=0;
    fn_408c70(&rect64,sp18,0xaaa,sp14,1);
  }
  sp28=0;
  {
    s32 i,n=g_00a6a310;
    if(n>0){
      for(i=0;i<g_00a6a310;i++){
        Entry408*e=&g_00a69b40[i];
        s32 vp=(s32)(s16)sp14,lo=e->f0,hi=e->f2,t,v,b,q;
        if(vp<lo||vp>hi){ if(lo<=hi) continue; if(vp<lo&&vp>hi) continue; }
        t=(s32)(s16)(vp-e->f4);
        v=(s32)(s16)(e->f6-vp);
        if(abs(t+v)>32000) continue;
        b=(s32)(s16)fn_40d010(t/2);
        q=(s32)(s16)fn_40d010(v/2);
        t=(s32)(s16)fn_40cff0((t-v)/2);
        q=t?abs(q*b/t):0;
        t=(q*sp18>>13)+1;
        if(t>g_00a69360){
          sp24=i; e->flags=2;
          if(sp18-t>=50) g_00a69360=t; else g_00a69360=sp18-50;
        }
      }
    }
    if(g_00a69360){ for(i=0;i<g_00a6a310;i++) if(i!=sp24&&g_00a69b40[i].flags==2) g_00a69b40[i].flags=0; }
  }
  {
    s32 t;
    fn_408700(0xaaa,(s32)(s16)(sp14-(s32)(s16)g_00a6933c)/4);
    t=fn_408b00((s32)(s16)sp14,8,0x10);
    sp24=t;
    if(t==0) g_00a6933c+=(s16)((s32)(s16)(sp14-(s32)(s16)g_00a6933c)/4);
    else if(t!=1){
      if(t&8) g_00a6933c=(s16)(g_00a6933c+0x2d8);
      if(t&0x10) g_00a6933c=(s16)(g_00a6933c-0x2d8);
      if(g_00a69360) g_00a69360=g_00a69360*120/100;
    }
  }
  {
    s32 n,i,q,s,t,x,y;
    sp2c=(s32)(s16)fn_40d010((s32)(s16)g_00a6933c);
    sp20=(s32)(s16)fn_40cff0((s32)(s16)g_00a6933c);
    if(g_00a69360){
      sp18-=g_00a69360;
      if(sp18<0x1e) sp18=0x1e;
    }
    n=(0x1e*g_00a5c7d8+500)/1000;
    if(g_00a69360){
      q=(sp18-g_00a69338)>>4; s=q;
      if(n>1){ i=n-1; do{ q>>=4; s+=q; }while(--i); }
    } else {
      q=(sp18-g_00a69338)>>2; s=q;
      if(n>1){ i=n-1; do{ q>>=2; s+=q; }while(--i); }
    }
    g_00a69338+=(s32)(s16)s;
    if(g_00a69338>sp18) g_00a69338=sp18;
    if(!(self->flags154&0x80u)){ g_00a69338=g_00a69360?sp18:(sp18+0x64); g_00a692f4=sp34; g_00a692fc=sp3c; }
    x=(g_00a692f4>>8)-(sp2c*g_00a69338>>14);
    y=(g_00a692fc>>8)-(sp20*g_00a69338>>14);
    if(!(self->flags154&0x80u)){ g_00a692c4=x; g_00a692cc=y; }
    else {
      t=x-g_00a692c4;
      g_00a692c4=g_00a692c4+t*48/256;
      t=y-(s32)g_00a692cc;
      g_00a692cc=(u32)((s32)g_00a692cc+t*48/256);
    }
  }
  out54[0]=0; out54[1]=0; sp28=0; g_00a69358=0;
  if(fn_4412f0(sp30,g_00a692f4>>8,g_00a692fc>>8,out54)){
    if(((out54[0]>>8)&0x20u)) g_00a69358|=1;
    fn_43b0f0(out54[1],out54);
    sp20=(s32)(s16)(out54[1]>>16);
    sp28=out54[0]&0x140081;
  }
  if(fn_4412f0(sp30,g_00a692c4,g_00a692cc,out54))
    if(((out54[0]>>8)&0x20u)) g_00a69358|=2;
  if(!g_00a69358){
    g_00a2d884=0; g_00a2d880=-g_00a692c4; g_00a2d898=g_00a692fc>>8;
    g_00a2d888=(s32)g_00a692cc; g_00a2d890=(-g_00a692f4)>>8; g_00a2d894=0;
    if(fn_441530(0x80)){ g_00a69358|=4; sp20=g_00a2d8a4; }
  }
  {
    s32 t;
    sp48=(s32)(s16)sp30->f2b8+(s32)(s16)sp30->f2b6;
    sp18=0;
    sp48=sp38;
    if(!(sp30->flags248&0x1000000u)){
      if(((sp30->flags294&0x1000u)||(sp30->flags248&0x20u)) && !sp30->f2ec){
          if(g_00a69358&5){
            t=sp20-sp38;
            if(t<0x15e&&t>0){
              sp38=(s32)(s16)sp30->f2b6; sp48=sp38;
              sp18=-(s32)(s16)sp30->f2b8*2; goto lr;
            }
          }
          sp48=sp38-(s32)(s16)sp30->f2b8;
          if((s16)sp30->f2b8>=0){
            t=(s32)(s16)sp30->f2b8*384; sp48+=t/256;
            t=-(s32)(s16)sp30->f2b8*100; sp38+=t/256;
          } else {
            sp48=(-sp30->f204)>>4;
            sp38+=(s32)(s16)sp30->f2b8;
          }
      } else {
          if(self->flags154&0x4000u) sp48=sp38+self->f176;
          else if(((sp30->flags248&0x10000u)&&sp28==0x40080)||(!(sp30->flags248&0x10000u)&&sp28==0x100001)) sp48=sp38+0x48;
      }
    lr:
      if(g_00a69358&5){ t=sp20-sp38; if(t>0&&t<0x1e) sp48-=0x1e; }
    }
    if(sp30->f2f1) sp48-=0x58;
    if((s16)sp30->f2c0==0x31) sp48-=0x64;
    if(g_00a69358){
      sp48+=0xbe; g_00a692f8=sp38+0x82;
      if(g_00a69360&&!sp30->f2f1) sp48+=(40*g_00a69360)/256;
    } else {
      if(g_00a69352&&!g_00a69354&&sp12&&sp12!=10&&sp12!=11&&sp12!=6&&sp12!=7) t=(sp12<0x29)?0xfa:0xc8;
      else t=0xc8;
      sp48+=t; g_00a692f8=sp38+0x6e;
    }
  }
  {
    s32 v=fn_454410(sp30,out54,sp38,&sp48),q,t,n,i;
    q=(sp48-g_00a692c8)/10;
    t=q;
    n=(0x1e*g_00a5c7d8+500)/1000;
    if(n>1){ i=n-1; do{ q=(q*10)/100; t+=q; }while(--i); }
    g_00a692c8+=(s16)t;
    if(v==1){ if(g_00a692c8>sp48) g_00a692c8=sp48; }
    else if(v==2){ if(g_00a692c8<sp48) g_00a692c8=sp48; }
    if(!(self->flags154&0x80u)){ g_00a692c8=sp48+0xc8; g_00a692f8=sp38-0x64; self->flags154|=0x80; }
  }
  sp30=(Obj407070 *)self->f148; if(!sp24){ g_00a692e4=g_00a692c4; g_00a692e8=g_00a692c8; g_00a692ec=g_00a692cc; }
  yaw68=fn_41ae90((g_00a692f4>>8)-(s32)g_00a692c4,(g_00a692fc>>8)-(s32)g_00a692cc);
  {
    s32 t=(sp34>>8)-g_00a692c4,v=(sp3c>>8)-(s32)g_00a692cc,d;
    if(self->f148->flags248&0x780000u){ fn_40c380(sp30,sp30->f60,out74); t+=-out74[0]*2; v+=out74[2]*2; }
    d=fn_41ae40(t*t+v*v);
    if(((sp30->flags294&0x1000u)||(sp30->flags248&0x20u))&&!sp30->f2ec) goto ac;
    if(sp30->flags248&0x10000u){ if(sp28!=0x40080) goto ac; t=0x4e; goto au; }
    if(sp28==0x100001){ t=0x4e; goto au; }
  ac:
    t=sp18;
  au:
  if(g_00a69360&&(!((sp30->flags294&0x1000u)||(sp30->flags248&0x20u))||sp30->f2ec)&&!sp30->f2f1){
    if((s16)sp30->f2c0<=0x32) t+=0x32;
    t-=(40*g_00a69360)/256;
    t+=sp48; t-=g_00a692f8;
    t=fn_41ae90(t,d)>>1;
  } else t=fn_41ae90(t/2+g_00a692c8-g_00a692f8,d);
    v=t-g_00a692d4; v&=0xfff;
    if((s16)v<=-0x800) v+=0x1000; else if((s16)v>=0x7ff) v-=0x1000;
    g_00a692d4+=(s32)(s16)v>>4;
    t=yaw68;
    v=t-g_00a692d8; v&=0xfff;
    if((s16)v<=-0x800) v+=0x1000; else if((s16)v>=0x7ff) v-=0x1000;
    g_00a692d8+=(s32)(s16)v>>1;
    g_00a692dc=0;
    if(g_00a5c7b4&0x20u) g_00a692d4+=fn_4534d0(self,0x28);
    if(g_00a5c7b4&0x20u) g_00a692d8+=fn_4534d0(self,0x12);
    g_00a692d4&=0xfff; g_00a692d8&=0xfff; g_00a692dc&=0xfff;
    if(g_00a371dc==1||g_00a371dc==2||g_00a371dc==(s16)0x83){
      self->f8=(s16)g_00a692d4; self->fa=(s16)g_00a692d8; self->fc=(s16)g_00a692dc;
      self->f0=(s16)g_00a692c4; self->f2=(s16)g_00a692c8; self->f4=(s16)(-g_00a692cc);
    }
  }
  fn_458c40(0xf0); return;
late:
  if(sp30->flags294&0x80000000u){
    s32 t=sp30->f200-g_00a69324,v=sp30->f208-(s32)g_00a6932c,ang,dist,i,q;
    t>>=8; v>>=8;
    ang=fn_41ae90(t,v);
    dist=fn_41ae40(t*t+v*v);
    q=(ang<<4)-sp14-0x2000;
    i=((s32)(s16)fn_40cff0((s16)q)*dist)>>14;
    sp20=i;
    t=i*sp28>>6; sp34=g_00a69324;
    sp34+=t; g_00a69324=sp34;
    t=i*sp24>>6; sp3c=g_00a6932c;
    sp3c+=t; g_00a6932c=sp3c;
  } else {
    sp34=sp30->f200; sp3c=sp30->f208;
    g_00a69324=sp30->f200; g_00a6932c=sp30->f208;
  }
  goto mainp;
}
