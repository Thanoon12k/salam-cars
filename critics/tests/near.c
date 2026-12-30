#define main main_
#include "citytest.c"
#undef main
int main(int c,char**v){int i,n;const Box*L[64];float x=atof(v[1]),z=atof(v[2]);freopen("/dev/null","w",stderr);r_shared_mtls();map_init();jobs_init();n=boxes_near(x,z,4,L,64);for(i=0;i<n;i++)printf("box x %.1f..%.1f z %.1f..%.1f y %.1f..%.1f\n",L[i]->x0,L[i]->x1,L[i]->z0,L[i]->z1,L[i]->y0,L[i]->y1);for(i=0;i<MAXV;i++)if(veh[i].on&&hypotf(veh[i].p.x-x,veh[i].p.z-z)<14)printf("veh %s %.1f %.1f\n",vdef[veh[i].def].model,veh[i].p.x,veh[i].p.z);return 0;}
