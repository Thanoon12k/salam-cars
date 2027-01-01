/* walks the hero straight at every awning post from 8 sides and measures how near he gets, and whether he gets past */
#define main main_old
#include "citytest.c"
#undef main
int main(void){int k,e,a,i,n=0,in=0,stuck=0,skip=0;float mn=9;srand(3);freopen("/dev/null","w",stderr);r_shared_mtls();map_init();nplay=1;hero[0].car=0;
 for(k=0;k<nshelf;k+=3)for(e=0;e<2;e++){const Shelf*q=&shelf[k];float u=e?q->half+1.725f:-q->half-.385f,px=q->x+q->ux*u-cosf(q->face)*.84f,pz=q->z+q->uz*u+sinf(q->face)*.84f;
  for(a=0;a<8;a++){Hero*h=&hero[0];float r=a*.7853982f+.07f,sx=px-cosf(r)*1.5f,sz=pz+sinf(r)*1.5f,x=sx,z=sz,m=9;if(box_push(&x,&z,.28f,.15f)){skip++;continue;}memset(h,0,sizeof*h);h->x=sx;h->z=sz;h->y=ground(sx,sz,0);h->ry=h->camyaw=r;pads[0].ly=-1;pads[0].lx=0;
   for(i=0;i<150;i++){h->camyaw=r;hero_tick(0,1/60.f);float d=hypotf(h->x-px,h->z-pz);if(d<m)m=d;}n++;if(m<.27f)in++;if(m<mn)mn=m;if(hypotf(h->x-sx,h->z-sz)<1.35f)stuck++;}}
 printf("%d walks at posts: %d went inside, nearest %.2f m, %d stopped before it, %d starts in a wall left out\n",n,in,mn,stuck,skip);return 0;}
