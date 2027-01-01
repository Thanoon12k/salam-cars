/* plays frame times of a made-up machine through pace(): time = base + pixels * k, shown on whole 1/60 s */
#include <stdio.h>
#include <math.h>
static double T; double plat_time(void){return T;} const char*game_id="x"; int r_w=1280,r_h=720;
volatile int plat_menu; static int first_view; static double tick_ = 1 / 60.;
#include "pace.inc"
int main(void){ static const double C[][2]={{8,6},{13,27},{22,22},{45,30},{13,20}}; static const char*N[]={"light","market day","market night","split night","market day, hidden skipped"}; int c,i; for(c=0;c<5;c++){ int cnt[4]={0},ch=0,o=step_; double t0=T,ms=0; int n=0; while(T-t0<180){ double px=r_w*(double)r_h/921600, g=(C[c][0]+C[c][1]*px)/1000; g=ceil(g*60-1e-6)/60; T+=g; ms+=g; n++; pace(); cnt[step_]++; if(step_!=o){ch++;o=step_;} } printf("%-28s %.1f pictures/s, sizes 720:%d%% 648:%d%% 576:%d%% 504:%d%%, %d changes in 3 min\n",N[c],n/ms,cnt[0]*100/n,cnt[1]*100/n,cnt[2]*100/n,cnt[3]*100/n,ch);} return 0; }
