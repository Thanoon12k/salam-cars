#include "/home/user/salam-cars/hills/hills.h"
#include "/home/user/salam-cars/common/snd.h"
void snd_play(int sfx, float vol, float pan){}
void snd_engine(int slot, float rpm, float load, float vol, int kind){}
void snd_skid(int slot, float vol){}
void snd_pan(int slot, float pan){}
void snd_wind(float vol){}
int main(void){int c,s,l;for(l=0;l<=8;l+=4)for(c=0;c<NCARS;c++){printf("lvl%d car%d:",l,c);for(int k=0;k<4;k++)upg[c][k]=l;for(s=0;s<NSTAGES;s++){P[0].car=c;sim_start(s,MODE_SOLO,1);float mxs=0;int t;double air=0;for(t=0;t<60*240&&!P[0].dead;t++){float a=P[0].b.a;float sl=atanf((terrain(P[0].b.x+2)-terrain(P[0].b.x-1))/3);float e=remainderf(a-sl,2*PI);int ag=P[0].ground[0]<=0&&P[0].ground[1]<=0;P[0].gas=ag?(e+P[0].b.w*.3f<-.1f):1;P[0].brk=ag?(e+P[0].b.w*.3f>.1f):(e>.6f);if(P[0].b.vx>15&&!ag)P[0].gas=.4;if(P[0].b.vx>mxs)mxs=P[0].b.vx;air+=ag;sim_tick();}
printf(" | %5.0fm %4.0fs v%2.0f %s f%d",P[0].dist,t/60.,mxs,P[0].dead==1?"HEAD":P[0].dead==2?"FUEL":"time",P[0].flips);}puts("");}
/* idle rest test */ P[0].car=0;sim_start(0,0,1);for(int t=0;t<300;t++)sim_tick();printf("rest x%.3f y%.3f a%.4f vx%.4f vy%.4f susp %.3f %.3f\n",P[0].b.x,P[0].b.y,P[0].b.a,P[0].b.vx,P[0].b.vy,P[0].susp[0],P[0].susp[1]);}
