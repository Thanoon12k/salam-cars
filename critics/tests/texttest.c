#include "../../../../../../home/user/salam-cars/common/gfx.h"
const char*game_title="t",*game_id="t";void game_init(void){}void game_tick(void){}void game_audio(float*l,int n){}int game_wants_quit(void){return 0;}
void game_draw(void){g_begin();g_vgrad(0,0,1280,720,RGB(60,120,200),RGB(240,200,150));
g_texto(640,80,90,RGB(255,220,60),RGB(40,20,10),A_CENTER,"سلام وأحمد: طلعات وگلبات");
g_text(1240,180,40,RGB(255,255,255),A_RIGHT,"شلونك عيني؟ اضغط \1 حتى تبدي، و\4 حتى تصعد السيارة");
g_text(1240,250,26,RGB(20,20,20),A_RIGHT,"المسافة: 1250 متر (الرقم القياسي 3400) - چاي وپاچة وڤلم، الأهوار لأنها لإلا");
g_textf(1240,300,18,RGB(20,20,20),A_RIGHT,"فلوسك: %d دينار، السرعة %d%% الوقت %d:%02d",25000,80,3,7);
g_text(40,360,30,RGB(255,255,255),A_LEFT,"R2 Salam 123");g_rrect(100,420,200,100,30,RGB(200,50,50));g_ring(450,470,50,12,RGB(0,90,80));g_circle(600,470,40,ALPHA(RGB(0,0,0),128));g_line(700,430,900,520,6,RGB(255,255,255));
g_text_wrap(1240,560,24,500,RGB(0,0,0),A_RIGHT,"هذا نص طويل حتى نجرب تقسيم السطور، لازم يطلع مرتب وما يعبر على العرض المحدد إله أبداً.");}
