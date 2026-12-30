#include "/home/user/salam-cars/hills/hills.h"
#include "/home/user/salam-cars/common/snd.h"
void snd_play(int a,float b,float c){} void snd_engine(int a,float b,float c,float d,int e){} void snd_skid(int a,float b){} void snd_pan(int a,float b){} void snd_wind(float a){}
int main(void){int s;for(s=0;s<NSTAGES;s++){sim_start(s,MODE_SOLO,1);printf("stage %d:",s);for(float a=0;a<1500;a+=100){float m=0,mx=0,l=0,cur=0;for(float x=a;x<a+100;x+=.5f){float sl=(terrain(x+1)-terrain(x-1))/2;if(sl>m){m=sl;mx=x;}if(sl>.5f){cur+=.5f;if(cur>l)l=cur;}else cur=0;}printf(" %.2f@%.0f/%.0f",m,mx,l);}puts("");}
 sim_start(1,MODE_SOLO,1);for(float x=236;x<262;x+=2)printf("%.0f:%.1f ",x,terrain(x));puts("");}
