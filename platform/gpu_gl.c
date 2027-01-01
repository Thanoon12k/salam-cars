/* OpenGL 3.3 core back end: cascaded sun shadows, PBR + image lighting, SSAO, bloom, filmic tone map. */
#include <SDL.h>
#include <SDL_opengl.h>
#include <SDL_opengl_glext.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../common/r3d.h"
#define GLF(X) X(PFNGLDISABLEVERTEXATTRIBARRAYPROC,DisableVertexAttribArray) X(PFNGLGENBUFFERSPROC,GenBuffers) X(PFNGLBINDBUFFERPROC,BindBuffer) X(PFNGLBUFFERDATAPROC,BufferData) X(PFNGLDELETEBUFFERSPROC,DeleteBuffers) \
 X(PFNGLGENVERTEXARRAYSPROC,GenVertexArrays) X(PFNGLBINDVERTEXARRAYPROC,BindVertexArray) X(PFNGLDELETEVERTEXARRAYSPROC,DeleteVertexArrays) X(PFNGLENABLEVERTEXATTRIBARRAYPROC,EnableVertexAttribArray) X(PFNGLVERTEXATTRIBPOINTERPROC,VertexAttribPointer) \
 X(PFNGLCREATESHADERPROC,CreateShader) X(PFNGLSHADERSOURCEPROC,ShaderSource) X(PFNGLCOMPILESHADERPROC,CompileShader) X(PFNGLGETSHADERIVPROC,GetShaderiv) X(PFNGLGETSHADERINFOLOGPROC,GetShaderInfoLog) X(PFNGLCREATEPROGRAMPROC,CreateProgram) X(PFNGLATTACHSHADERPROC,AttachShader) X(PFNGLLINKPROGRAMPROC,LinkProgram) X(PFNGLGETPROGRAMIVPROC,GetProgramiv) X(PFNGLGETPROGRAMINFOLOGPROC,GetProgramInfoLog) X(PFNGLUSEPROGRAMPROC,UseProgram) \
 X(PFNGLGETUNIFORMLOCATIONPROC,GetUniformLocation) X(PFNGLUNIFORM1IPROC,Uniform1i) X(PFNGLUNIFORM1FPROC,Uniform1f) X(PFNGLUNIFORM2FPROC,Uniform2f) X(PFNGLUNIFORM3FPROC,Uniform3f) X(PFNGLUNIFORM4FPROC,Uniform4f) X(PFNGLUNIFORM3FVPROC,Uniform3fv) X(PFNGLUNIFORM4FVPROC,Uniform4fv) X(PFNGLUNIFORMMATRIX4FVPROC,UniformMatrix4fv) X(PFNGLBINDATTRIBLOCATIONPROC,BindAttribLocation) \
 X(PFNGLGENFRAMEBUFFERSPROC,GenFramebuffers) X(PFNGLDELETEFRAMEBUFFERSPROC,DeleteFramebuffers) X(PFNGLBINDFRAMEBUFFERPROC,BindFramebuffer) X(PFNGLFRAMEBUFFERTEXTURE2DPROC,FramebufferTexture2D) X(PFNGLFRAMEBUFFERTEXTURELAYERPROC,FramebufferTextureLayer) X(PFNGLGENRENDERBUFFERSPROC,GenRenderbuffers) X(PFNGLBINDRENDERBUFFERPROC,BindRenderbuffer) X(PFNGLRENDERBUFFERSTORAGEMULTISAMPLEPROC,RenderbufferStorageMultisample) X(PFNGLFRAMEBUFFERRENDERBUFFERPROC,FramebufferRenderbuffer) X(PFNGLBLITFRAMEBUFFERPROC,BlitFramebuffer) X(PFNGLGENSAMPLERSPROC,GenSamplers) X(PFNGLBINDSAMPLERPROC,BindSampler) X(PFNGLSAMPLERPARAMETERIPROC,SamplerParameteri) X(PFNGLCHECKFRAMEBUFFERSTATUSPROC,CheckFramebufferStatus) \
 X(PFNGLACTIVETEXTUREPROC,ActiveTexture) X(PFNGLCOMPRESSEDTEXIMAGE2DPROC,CompressedTexImage2D) X(PFNGLTEXIMAGE3DPROC,TexImage3D)
#define glActiveTexture q_glActiveTexture
#define glCompressedTexImage2D q_glCompressedTexImage2D
#define glTexImage3D q_glTexImage3D
#define DECL(t, n) static t gl##n;
GLF(DECL)
#define NC 3
static SDL_Window *win; static GLuint pshadow, plit, psky, ppost, pbloom, pssao, pui, vao0, shtex, shfbo; static int shsize = 2048, msaa = 4;
static GLuint msfbo, mscol, msdep, hfbo, htex, dtex, aofbo[2], aotex[2], bfbo[6], btex[6], uitex; static int bw[6], bh[6], W, H, uiw, uih; static float aniso = 1;
static const char *VS_COMMON = "#version 330 core\n"
 "layout(location=0) in vec3 aP; layout(location=1) in vec4 aN; layout(location=2) in vec2 aT; layout(location=3) in vec4 aC; layout(location=4) in vec3 aP2; layout(location=5) in vec4 aN2;\n"
 "uniform mat4 uM,uVP; uniform vec4 uWind; uniform float uUV,uBl,uPS; uniform int uF;\n"
 "vec3 wpos(){ vec4 w=uM*vec4(mix(aP,aP2,uBl)*uPS,1.0); if((uF&8)!=0){ float k=aN.w*uWind.x; float p=dot(w.xz,vec2(.35,.21)); w.x+=k*(sin(uWind.y*1.7+p)*.6+sin(uWind.y*4.1+p*2.3+aT.x*3.0)*.25); w.z+=k*sin(uWind.y*1.3+p*1.7)*.35; w.y-=k*k*.1; } return w.xyz; }\n";
static const char *VS_SHADOW = "out vec2 vT; void main(){ vT=aT*uUV; gl_Position=uVP*vec4(wpos(),1.0); }";
static const char *FS_SHADOW = "#version 330 core\nin vec2 vT; uniform sampler2D uAlb; uniform int uF; void main(){ if((uF&1)!=0 && texture(uAlb,vT).a<.45) discard; }";
static const char *VS_LIT = "out vec3 vP,vO; centroid out vec3 vN; out vec2 vT; out vec4 vC; out float vW; void main(){ vec3 w=wpos(); vP=w; vO=aP*uPS; vW=aN.w; vN=mat3(uM)*mix(aN.xyz,aN2.xyz,uBl); vT=((uF&128)!=0?w.xz:aT)*uUV; vC=aC; gl_Position=uVP*vec4(w,1.0); }";
static const char *FS_SKYF = "const float PI=3.14159265; uniform sampler2D uSky; uniform vec3 uSun,uSunC,uFog,uGnd,uEye; uniform vec4 uFogP; uniform vec3 uSH[9]; uniform float uSkyG; uniform vec2 uRot;\n"
 "vec3 rs(vec3 d){ return vec3(d.x*uRot.x-d.z*uRot.y,d.y,d.x*uRot.y+d.z*uRot.x); }\n"
 "vec3 skydec(vec3 c){ c=pow(c,vec3(2.2)); return c/(1.0-min(c,vec3(.985))); }\n"
 "vec2 skyuv(vec3 d){ float u=atan(d.z,d.x)/(2.0*PI); return vec2(u<0.0?u+1.0:u, acos(clamp(d.y,-1.0,1.0))/PI*2.0); }\n"
 "vec3 skyl(vec3 d,float lod){ vec3 q=d; q.y=max(q.y,.004); vec3 c=skydec(textureLod(uSky,skyuv(rs(normalize(q))),lod).rgb)*uSkyG; return mix(c,uGnd,1.0-smoothstep(-.06-lod*.05,.02+lod*.03,d.y)); }\n"
 "vec3 irr(vec3 n){ n=rs(n); return max(vec3(0),uSH[0]*.282095+uSH[1]*.488603*n.y+uSH[2]*.488603*n.z+uSH[3]*.488603*n.x+uSH[4]*1.092548*n.x*n.y+uSH[5]*1.092548*n.y*n.z+uSH[6]*.315392*(3.0*n.y*n.y-1.0)+uSH[7]*1.092548*n.x*n.z+uSH[8]*.546274*(n.x*n.x-n.z*n.z)); }\n"
 "uniform vec3 uFogQ; float hfog(float k,float hk,float y,float dy,float d){ float t=dy/hk; return k*exp(-clamp(y/hk,-2.0,30.0))*d*(abs(t)>1e-3?(1.0-exp(-max(t,-20.0)))/t:1.0); }\n"
 "vec3 fog(vec3 c,vec3 p){ vec3 v=p-uEye; float d=length(v); vec3 r=v/max(d,1e-3); float od=hfog(uFogP.x,uFogP.y,max(uEye.y,-40.0),r.y*d,d)+hfog(uFogQ.x,uFogQ.y,uEye.y-uFogQ.z,r.y*d,d); float f=1.0-exp(-od); vec3 fc=mix(uFog,skyl(normalize(vec3(r.x,.10,r.z)),5.0),.5); fc+=uSunC*.18*pow(max(dot(r,uSun),0.0),8.0); return mix(c,fc,clamp(f,0.0,1.0)); }\n";
static const char *FS_LIT =
 "in vec3 vP,vO; centroid in vec3 vN; in vec2 vT; in vec4 vC; in float vW; out vec4 oC; uniform sampler2D uAl2,uNr2; uniform float uUV2,uTime,uCl; uniform vec4 uDust; uniform sampler2D uAlb,uNrm; uniform sampler2DArrayShadow uSh; uniform mat4 uSM[3]; uniform vec4 uTint; uniform vec4 uMat; uniform int uF; uniform int uNO; uniform mat4 uOM[4]; uniform vec4 uOH[4]; uniform int uNB; uniform vec4 uBd[6]; uniform float uSoft; uniform int uNL; uniform vec4 uLP[8]; uniform vec4 uLC[8]; uniform vec4 uLD[8];\n"
 "uniform sampler2DArray uShD; uniform vec3 uShR[3]; /* x metres across the map, y depth range in metres, z texel in metres */\n"
 "float shc(int c,vec3 p,vec3 n,float nl,out float w){ vec3 R=uShR[c]; vec3 s=(uSM[c]*vec4(p+n*(.008+R.z*(.6+1.4*(1.0-nl))),1.0)).xyz*.5+.5; vec2 e=abs(s.xy-.5); w=clamp((.492-max(e.x,e.y))*12.0,0.0,1.0); if(w<=0.0) return 1.0;\n"
 " vec2 gr=vec2(dot(vec3(uSM[c][0][0],uSM[c][1][0],uSM[c][2][0]),n),dot(vec3(uSM[c][0][1],uSM[c][1][1],uSM[c][2][1]),n))*R.x*R.x*.5/(max(nl,.2)*R.y);\n"
 " float z=min(s.z,1.0)-1.2*R.z/R.y, sr=max(.09*uSoft,2.0*R.z)/R.x, zb=0.0, nb=0.0;\n"
 " for(int i=0;i<6;i++){ float k=sqrt((float(i)+.5)/6.0)*sr,b=float(i)*2.39996; vec2 o=vec2(cos(b),sin(b))*k; float d=texture(uShD,vec3(s.xy+o,float(c))).r; if(d<z+dot(o,gr)){ zb+=z-d; nb+=1.0; } }\n"
 " if(nb<.5) return 1.0; float rad=clamp(zb/nb*R.y*.011*uSoft,1.1*R.z,max(.09*uSoft,2.0*R.z))/R.x, r=0.0;\n"
 " for(int i=0;i<16;i++){ float k=sqrt((float(i)+.5)/16.0)*rad,b=float(i)*2.39996; vec2 o=vec2(cos(b),sin(b))*k; r+=texture(uSh,vec4(s.xy+o,float(c),z+dot(o,gr))); } return r/16.0; }\n"
 "float shadow(vec3 p,vec3 n){ float nl=clamp(dot(n,uSun),0.0,1.0),l=1.0,w; float o=0.0; for(int c=0;c<3;c++){ float s=shc(c,p,n,nl,w); o+=l*w*s; l*=1.0-w; if(l<=0.0) break; } return o+l; }\n"
 "float carocc(vec3 p,vec3 n){ float o=1.0; for(int i=0;i<uNO;i++){ vec3 q=(uOM[i]*vec4(p,1.0)).xyz; vec4 h=uOH[i]; vec2 d=abs(q.xz)-h.xy; float t=max(d.x,d.y), m=length(max(d,0.0)); if(m>3.0) continue; float k=t<0.0?1.0-.5*(1.0+t/sqrt(t*t+h.z*h.z)):.5*(1.0-m/sqrt(m*m+h.w*h.w*.25)); k*=(1.0-smoothstep(h.z*.5,h.z+.12,q.y))*clamp(n.y*.5+.6,0.0,1.0); o*=1.0-k*.8; } for(int i=0;i<uNB;i++){ vec2 q=p.xz-uBd[i].xz; float h=p.y-uBd[i].y; o*=1.0-.55*exp(-dot(q,q)*9.0)*(1.0-smoothstep(.05,.35,abs(h)))*clamp(n.y,0.0,1.0); } return o; }\n"
	 "float lampsh(vec3 p,vec3 l){ float o=1.0; for(int i=0;i<uNO;i++){ vec3 q=(uOM[i]*vec4(p,1.0)).xyz, d=mat3(uOM[i])*l; vec4 h=uOH[i]; d+=(step(0.0,d)*2.0-1.0)*1e-4; vec3 iv=1.0/d, m=(q-vec3(0.0,(h.z+h.w)*.5,0.0))*iv, k=abs(iv)*vec3(h.x,(h.w-h.z)*.5,h.y), a=-m-k, e=-m+k; float c=(min(min(e.x,e.y),min(e.z,1.0))-max(max(a.x,a.y),max(a.z,0.0)))*length(d); o*=1.0-.9*smoothstep(0.0,.45,c); }\n"
	 " for(int i=0;i<uNB;i++){ vec2 q=uBd[i].xz-p.xz; float t=clamp(dot(q,l.xz)/max(dot(l.xz,l.xz),1e-4),0.0,1.0), m=length(q-l.xz*t), y=(p.y+l.y*t-uBd[i].y)/uBd[i].w, s=.03+.35*t, r=.13+.08*smoothstep(.42,.55,y)-.11*smoothstep(.80,.90,y); o*=1.0-.85*(p.y-uBd[i].y<.08?1.0:smoothstep(.2,.6,t*length(l)))*(1.0-smoothstep(r-s*.5,r+s,m))*(1.0-smoothstep(.97,1.03,y))*smoothstep(-.06,0.0,y); } return o; }\n"
 "float hs(vec2 p){ return fract(sin(dot(p,vec2(127.1,311.7)))*43758.5); } float vn(vec2 p){ vec2 i=floor(p),f=fract(p); f=f*f*(3.0-2.0*f); return mix(mix(hs(i),hs(i+vec2(1,0)),f.x),mix(hs(i+vec2(0,1)),hs(i+vec2(1,1)),f.x),f.y); }\n"
 "float clouds(vec3 p){ vec2 q=(p.xz-uSun.xz*(p.y/max(uSun.y,.15)))*.017+vec2(uTime*.022,uTime*.009); float n=vn(q)*.62+vn(q*2.3+7.0)*.28+vn(q*5.1)*.10; return mix(1.0,1.0-uCl,smoothstep(.50,.68,n)); }\n"
 "float D(float nh,float a){ float a2=a*a, d=nh*nh*(a2-1.0)+1.0; return a2/(PI*d*d); }\n"
 "float Vis(float nl,float nv,float a){ float k=a*.5; return .25/((nl*(1.0-k)+k)*(nv*(1.0-k)+k)); }\n"
 "vec3 brdf(vec3 L,vec3 Lc,vec3 n,vec3 v,vec3 alb,vec3 f0,float a){ float nl=max(dot(n,L),0.0); if(nl<=0.0) return vec3(0); vec3 h=normalize(L+v); float nv=max(dot(n,v),.02),nh=max(dot(n,h),0.0),vh=clamp(dot(v,h),0.0,1.0); vec3 F=f0+(1.0-f0)*pow(1.0-vh,5.0); return Lc*nl*(alb*(1.0-F)+min(vec3(40.0),D(nh,a)*Vis(nl,nv,a)*F*PI)); }\n"
 "void main(){\n"
 " vec4 al=texture(uAlb,vT); bool cut=(uF&1)!=0, paint=(uF&2)!=0, glass=(uF&4)!=0; if(cut){ float w=max(fwidth(al.a),1e-3); al.a=clamp((al.a-.45)/w+.5,0.0,1.0); if(al.a<.05) discard; }\n"
 " if((uF&64)!=0){ vec4 c=al*vec4(vC.rgb*vC.rgb,vC.a)*uTint; c.rgb*=irr(vec3(0,1,0))*.6+uSunC*.35; oC=vec4(fog(c.rgb,vP),c.a); return; }\n"
 " if((uF&8192)!=0){ vec3 v=normalize(uEye-vP); float d=length(uEye-vP); vec2 p=vP.xz; vec2 q=vec2(0); float am=.055,fr0=.9; for(int i=0;i<6;i++){ float an=float(i)*1.9+.4; vec2 w=vec2(cos(an),sin(an)); float ph=dot(p,w)*fr0+uTime*sqrt(fr0*9.8)*.45+float(i)*2.1; q+=w*cos(ph)*am*exp(-d*fr0*.018); fr0*=1.83; am*=.86; } vec3 n=normalize(vec3(-q.x,1.0,-q.y)); float s=shadow(vP,vec3(0,1,0)); float f=.02+.98*pow(1.0-clamp(dot(n,v),0.0,1.0),5.0); vec3 r=reflect(-v,n); r.y=abs(r.y); vec3 deep=vC.rgb*vC.rgb*uTint.rgb; vec3 h=normalize(v+uSun); vec3 c=deep*(irr(n)+uSunC*s*.35)*(1.0-f)+skyl(normalize(r),1.2)*f*mix(.75,1.0,s)+uSunC*s*min(D(max(dot(n,h),0.0),.006)*.010,14.0); oC=vec4(fog(c,vP),1.0); return; }\n"
 " float dst=0.0; if((uF&4096)!=0){ vec2 t2=vP.xz*uUV2; vec4 a2=texture(uAl2,t2); a2.rgb=mix(a2.rgb,texture(uAl2,t2*.217+.31).rgb,.38); al.rgb=mix(al.rgb,texture(uAlb,vT*.231+.17).rgb,.42); float k=vW, e=4.0*k*(1.0-k); k=clamp(k+(dot(a2.rgb-al.rgb,vec3(.6)))*e*1.2+(fract(sin(dot(floor(vP.xz*31.0),vec2(12.9898,78.233)))*43758.5)-.5)*e*.18,0.0,1.0); dst=smoothstep(.12,.88,k); al.rgb=mix(al.rgb,a2.rgb,dst); }\n"
 " vec3 v=normalize(uEye-vP); vec3 g=normalize(vN); if(!gl_FrontFacing && (uF&1025)!=0) g=-g; vec3 n=g; float rough=uMat.x, ao=1.0;\n"
 " if(uMat.z>0.0){ vec4 t=texture(uNrm,vT); if((uF&4096)!=0) t=mix(t,texture(uNr2,vP.xz*uUV2),dst); vec3 m=vec3(t.a*2.0-1.0,t.g*2.0-1.0,0.0); m.xy*=uMat.z; m.z=sqrt(max(.05,1.0-dot(m.xy,m.xy))); vec3 dp1=dFdx(vP),dp2=dFdy(vP); vec2 d1=dFdx(vT),d2=dFdy(vT); vec3 p2=cross(dp2,g),p1=cross(g,dp1); vec3 T=p2*d1.x+p1*d2.x,B=p2*d1.y+p1*d2.y; float iv=inversesqrt(max(max(dot(T,T),dot(B,B)),1e-20)); n=normalize(T*iv*m.x+B*iv*m.y+g*m.z); rough*=t.r*1.15; ao*=t.b; }\n"
 " rough=clamp(rough,.06,1.0); vec3 alb=al.rgb*vC.rgb*vC.rgb*uTint.rgb; float bao=vC.a; ao*=bao; float metal=(uF&256)!=0?1.0:0.0; vec3 f0=mix(vec3(.04*(1.0-rough*.55)),alb,metal); alb*=1.0-metal;\n"
 " float coat=1.0; if((uF&6)!=0 && uDust.w>0.0){ float nz=sin(vO.x*7.1+sin(vO.y*9.0)*1.3)*sin(vO.x*2.3+vO.z*5.0)*.5+.5; float du=uDust.w*clamp(smoothstep(.95,.18,vO.y+nz*.22)+max(g.y,0.0)*.12,0.0,1.0); if(paint) alb=mix(alb,uDust.rgb,du*.85); coat=1.0-du*.85; }\n"
 " float s=shadow(vP,g); if(uCl>0.0) s*=clouds(vP); float a=rough*rough; vec3 sunc=uSunC*s*mix(1.0,min(1.0,bao*1.4),.5); float nv=clamp(dot(n,v),0.0,1.0); vec3 r=reflect(-v,n);\n"
 " vec3 c=vec3(0);\n"
 " if(paint){ float fl=fract(sin(dot(floor(vT*900.0),vec2(12.9898,78.233)))*43758.5); c+=brdf(uSun,sunc,g,v,alb*.72,mix(vec3(.02),alb,.35),.26+.08*fl); }\n"
 " else c+=brdf(uSun,sunc,n,v,alb,f0,a);\n"
 " if((uF&2048)!=0){ float w=dot(n,uSun); c+=alb*sunc*vec3(1.0,.42,.26)*max(0.0,smoothstep(-.45,.35,w)-max(w,0.0))*.34; }\n"
 " if(cut){ float tr=max(dot(-g,uSun),0.0)*.55+pow(max(dot(-v,uSun),0.0),4.0)*.35; c+=alb*vec3(1.15,1.2,.6)*sunc*tr; }\n"
 " vec3 ir=irr(n); ir=mix(ir,vec3(dot(ir,vec3(.2126,.7152,.0722))),.40)*1.12; ao*=carocc(vP,g); vec3 amb=ir*alb*ao; vec3 bounce=uGnd*alb*ao*max(0.0,-n.y*.5+.3)*.5; c+=amb+bounce;\n"
 " vec3 F=f0+(max(vec3(1.0-rough),f0)-f0)*pow(1.0-nv,5.0); float so=clamp(pow(nv+ao,exp2(-16.0*a-1.0))-1.0+ao,0.0,1.0); vec3 er=skyl(r,rough*8.0); er=mix(er,vec3(dot(er,vec3(.2126,.7152,.0722))),metal*.7)+metal*.10*uSkyG; vec3 env=er*F*so/(1.0+a*1.5); if(paint) env=mix(vec3(dot(env,vec3(.2126,.7152,.0722))),env,.35); c+=env*(paint?.35:cut?.10:1.0);\n"
 " if(paint||glass){ vec3 rg=reflect(-v,g); float fr=(.045+.955*pow(1.0-clamp(dot(g,v),0.0,1.0),5.0))*coat; if(paint) fr=mix(fr,.045,smoothstep(.15,.6,length(fwidth(g)))); vec3 e=skyl(rg,glass?0.0:1.0); if(paint) e=mix(vec3(dot(e,vec3(.2126,.7152,.0722))),e,.35); float gr=smoothstep(-.25,.05,rg.y); e=mix(uGnd*.7,e,gr)*mix(.55,1.0,bao); vec3 h=normalize(uSun+v); float sp=D(max(dot(g,h),0.0),.0035)*.02; vec3 cl=e*fr+uSunC*s*min(sp,30.0)*fr*4.0; if(glass){ float al2=clamp(uTint.a+fr,0.0,1.0); oC=vec4(fog((c*uTint.a+cl)/al2,vP),al2); return; } c=c*(1.0-fr)+cl; }\n"
 " for(int i=0;i<uNL;i++){ vec3 L=uLP[i].xyz-vP, L0=L; float d2=dot(L,L); L*=inversesqrt(d2); float at=clamp(1.0-d2/(uLP[i].w*uLP[i].w),0.0,1.0); at=at*at/(d2*.12+1.0); if(uLD[i].w>-1.0) at*=smoothstep(uLD[i].w,min(1.0,uLD[i].w+.12),dot(-L,uLD[i].xyz)); if(at*uLC[i].x>0.004 && dot(g,L)>-.1) c+=brdf(L,uLC[i].rgb*(at*lampsh(vP+g*.02,L0)),n,v,alb,f0,a); }\n"
 " if((uF&16)!=0) c+=al.rgb*uTint.rgb*vC.rgb*uMat.y; oC=vec4(fog(c,vP),cut?al.a:1.0); }";
static const char *VS_FS = "#version 330 core\nout vec2 vT; void main(){ vec2 p=vec2(float((gl_VertexID<<1)&2),float(gl_VertexID&2)); vT=p; gl_Position=vec4(p*2.0-1.0,0.0,1.0); }";
static const char *FS_SKY = "in vec2 vT; out vec4 oC; uniform vec3 uX,uY,uZ; void main(){ vec3 d=normalize(uZ+uX*(vT.x*2.0-1.0)+uY*(vT.y*2.0-1.0)); vec3 c=skyl(d,0.0); float s=dot(d,uSun); c+=uSunC*(smoothstep(.99985,.99996,s)*30.0+pow(max(s,0.0),900.0)*1.2+pow(max(s,0.0),60.0)*.12)*step(0.0,d.y+.02); float h=exp(-max(d.y,0.0)*11.0); vec3 fc=mix(uFog,skyl(normalize(vec3(d.x,.10,d.z)),5.0),.5); c=mix(c,fc,h*.8*clamp(uFogP.x*400.0,0.0,1.0)); oC=vec4(c,1.0); }";
static const char *FS_BLOOM = "#version 330 core\nin vec2 vT; out vec4 oC; uniform sampler2D uA; uniform vec2 uPx; uniform int uMode; void main(){ vec3 c; if(uMode==0){ c=texture(uA,vT+uPx*vec2(-.5,-.5)).rgb+texture(uA,vT+uPx*vec2(.5,-.5)).rgb+texture(uA,vT+uPx*vec2(-.5,.5)).rgb+texture(uA,vT+uPx*vec2(.5,.5)).rgb; c*=.25; c=min(c,vec3(24.0)); } else { c=texture(uA,vT).rgb*.25; for(int i=0;i<4;i++){ vec2 o=vec2(i<2?-1.0:1.0,(i&1)==0?-1.0:1.0)*uPx; c+=texture(uA,vT+o).rgb*.1875; } } oC=vec4(c,1.0); }";
static const char *FS_SSAO = "#version 330 core\nin vec2 vT; out vec4 oC; uniform sampler2D uD,uA; uniform vec4 uPr; uniform vec4 uRc; uniform vec2 uPx; uniform int uMode;\n"
 "uniform vec4 uSS; vec2 sn(vec2 t){ vec2 R=vec2(textureSize(uD,0)); return (floor(t*R-.25)+.5)/R; } float lz(vec2 t){ float d=texture(uD,sn(t)).r*2.0-1.0; return uPr.w/(d+uPr.z); } vec3 vp(vec2 t){ t=sn(t); float z=lz(t); vec2 q=(t-uRc.xy)/uRc.zw*2.0-1.0; return vec3(q*uPr.xy*z,-z); }\n"
 "void main(){ if(uMode==1){ float z=lz(vT),s=0.0,w=0.0,g=0.0; for(int x=-2;x<2;x++) for(int y=-2;y<2;y++){ vec2 t=vT+(vec2(x,y)+.5)*uPx; float k=max(0.0,1.0-abs(lz(t)-z)/(z*.03+.05)); vec2 q=texture(uA,t).rg; s+=q.r*k; w+=k; g+=q.g; } oC=vec4(w>.01?s/w:1.0,g/16.0,0,1); return; }\n"
 " float g=0.0; if(uSS.z>0.0){ vec2 q=vT,dt=(uSS.xy-vT)/20.0; q+=dt*fract(52.9829189*fract(dot(gl_FragCoord.xy,vec2(.06711056,.00583715)))); float wt=0.0; for(int i=0;i<20;i++){ float k=1.0-float(i)*.03; g+=(q.x>uRc.x&&q.x<uRc.x+uRc.z&&q.y<uRc.y+uRc.w?step(.99999,texture(uD,q).r):1.0)*k; wt+=k; q+=dt; } vec2 e=(vT-uSS.xy)/uRc.zw*vec2(uSS.w,1.0); g/=wt; g*=g*uSS.z*exp(-dot(e,e)*4.0); }\n"
 " vec3 p=vp(vT); if(-p.z>140.0){ oC=vec4(1,g,0,1); return; } vec3 n=normalize(cross(dFdx(p),dFdy(p))); float a=fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5)*6.283; float R=min(.9,.12+.05*-p.z), o=0.0; vec2 sc=R/(uPr.xy*-p.z)*.5*uRc.zw; for(int i=0;i<14;i++){ float r=(float(i)+.5)/14.0; float b=a+float(i)*2.4; vec2 t=vT+vec2(cos(b),sin(b))*r*sc; t=clamp(t,uRc.xy+.002,uRc.xy+uRc.zw-.002); vec3 d=vp(t)-p; float l2=dot(d,d); o+=max(0.0,dot(d,n)-.006*-p.z-.010)/(l2+.01)*max(0.0,1.0-l2/(R*R)); } oC=vec4(clamp(1.0-o*2.4*R/14.0*1.6,0.0,1.0),g,0,1); }";
static const char *FS_POST = "#version 330 core\nin vec2 vT; out vec4 oC; uniform sampler2D uA,uB,uAO; uniform vec4 uP; uniform vec3 uSC; vec3 aces(vec3 x){ return clamp((x*(2.51*x+.03))/(x*(2.43*x+.59)+.14),0.0,1.0); }\n"
 "void main(){ vec3 c=texture(uA,vT).rgb; vec2 aog=texture(uAO,vT).rg; float ao=aog.r; float l=dot(c,vec3(.2126,.7152,.0722)); c*=mix(ao,1.0,clamp(l*.35,0.0,.6)); c=mix(c,texture(uB,vT).rgb,uP.y); c+=uSC*aog.g; vec2 q=vT-.5; c*=1.0-dot(q,q)*.22; c=aces(c*uP.x*.78); l=dot(c,vec3(.2126,.7152,.0722)); c=mix(vec3(l),c,uP.z); c=pow(c,vec3(1.0/2.2)); c+=(fract(sin(dot(gl_FragCoord.xy,vec2(12.9898,78.233)))*43758.5)-.5)/200.0; oC=vec4(c,1.0); }";
static const char *FS_UI = "#version 330 core\nin vec2 vT; out vec4 oC; uniform sampler2D uA; void main(){ oC=texture(uA,vec2(vT.x,1.0-vT.y)); }";
static GLuint prog(const char *v0, const char *v1, const char *f0, const char *f1, const char *f2) {
    GLuint p = glCreateProgram(), v = glCreateShader(GL_VERTEX_SHADER), f = glCreateShader(GL_FRAGMENT_SHADER); const char *vs[2] = {v0, v1}, *fs[3] = {f0, f1, f2}; GLint ok; char l[2000];
    glShaderSource(v, v1 ? 2 : 1, vs, 0); glCompileShader(v); glGetShaderiv(v, GL_COMPILE_STATUS, &ok); if (!ok) { glGetShaderInfoLog(v, 2000, 0, l); fprintf(stderr, "VS: %s\n", l); }
    glShaderSource(f, f2 ? 3 : f1 ? 2 : 1, fs, 0); glCompileShader(f); glGetShaderiv(f, GL_COMPILE_STATUS, &ok); if (!ok) { glGetShaderInfoLog(f, 2000, 0, l); fprintf(stderr, "FS: %s\n", l); }
    glAttachShader(p, v); glAttachShader(p, f); glLinkProgram(p); glGetProgramiv(p, GL_LINK_STATUS, &ok); if (!ok) { glGetProgramInfoLog(p, 2000, 0, l); fprintf(stderr, "LINK: %s\n", l); } return p;
}
#define U(p, n) glGetUniformLocation(p, n)
static void tparam(GLenum t, int min, int mag, int wr) { glTexParameteri(t, GL_TEXTURE_MIN_FILTER, min); glTexParameteri(t, GL_TEXTURE_MAG_FILTER, mag); glTexParameteri(t, GL_TEXTURE_WRAP_S, wr); glTexParameteri(t, GL_TEXTURE_WRAP_T, wr); }
static GLuint rawsmp;
int gpu_init(void *w) {
    win = w;
#define LOAD(t, n) gl##n = (t)SDL_GL_GetProcAddress("gl" #n); if (!gl##n) { fprintf(stderr, "no gl" #n "\n"); return 0; }
    GLF(LOAD)
    glGetFloatv(0x84FF, &aniso); if (aniso > 8) aniso = 8; if (glGetError()) aniso = 1;
    glGenVertexArrays(1, &vao0);
    pshadow = prog(VS_COMMON, VS_SHADOW, FS_SHADOW, 0, 0); plit = prog(VS_COMMON, VS_LIT, "#version 330 core\n", FS_SKYF, FS_LIT); psky = prog(VS_FS, 0, "#version 330 core\n", FS_SKYF, FS_SKY); ppost = prog(VS_FS, 0, FS_POST, 0, 0); pbloom = prog(VS_FS, 0, FS_BLOOM, 0, 0); pssao = prog(VS_FS, 0, FS_SSAO, 0, 0); pui = prog(VS_FS, 0, FS_UI, 0, 0);
    glGenTextures(1, &shtex); glGenSamplers(1, &rawsmp); glSamplerParameteri(rawsmp, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glSamplerParameteri(rawsmp, GL_TEXTURE_MAG_FILTER, GL_NEAREST); glSamplerParameteri(rawsmp, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glSamplerParameteri(rawsmp, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glSamplerParameteri(rawsmp, GL_TEXTURE_COMPARE_MODE, GL_NONE); glBindSampler(6, rawsmp); glGenFramebuffers(1, &shfbo); glGenTextures(1, &uitex); return 1;
}
int gpu_tex(int fmt, int w, int h, int mips, const uint8_t *d, int size, int clamp) {
    GLuint t; int i, b = fmt & 1 ? 16 : 8; static const int F[4] = {0x83F0, 0x83F3, 0x8C4C, 0x8C4F}; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); (void)size;
    for (i = 0; i < mips; i++) { int s = ((w + 3) / 4) * ((h + 3) / 4) * b; glCompressedTexImage2D(GL_TEXTURE_2D, i, F[fmt], w, h, 0, s, d); d += s; w = w > 1 ? w / 2 : 1; h = h > 1 ? h / 2 : 1; }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, mips - 1); tparam(GL_TEXTURE_2D, GL_LINEAR_MIPMAP_LINEAR, GL_LINEAR, clamp ? GL_CLAMP_TO_EDGE : GL_REPEAT); if (clamp) glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); if (aniso > 1) glTexParameterf(GL_TEXTURE_2D, 0x84FE, aniso); return (int)t;
}
static void upload(Mesh *m, const Vtx *v, int nv, const uint16_t *i, int ni, int use) { glBindVertexArray(m->vb); { GLuint *b = m->gpu; glBindBuffer(GL_ARRAY_BUFFER, b[0]); glBufferData(GL_ARRAY_BUFFER, nv * sizeof(Vtx), v, use); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b[1]); glBufferData(GL_ELEMENT_ARRAY_BUFFER, ni * 2, i, use); } }
void gpu_mesh_create(Mesh *m, const Vtx *v, int nv, const uint16_t *i, int ni) {
    GLuint a, *b = malloc(8); int k; glGenVertexArrays(1, &a); glGenBuffers(2, b); m->vb = (int)a; m->gpu = b; upload(m, v, nv, i, ni, GL_STATIC_DRAW); for (k = 0; k < 4; k++) glEnableVertexAttribArray(k);
    glVertexAttribPointer(0, 3, GL_FLOAT, 0, 32, (void *)0); glVertexAttribPointer(1, 4, GL_SHORT, 1, 32, (void *)12); glVertexAttribPointer(2, 2, GL_FLOAT, 0, 32, (void *)20); glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, 32, (void *)28);
}
void gpu_mesh_update(Mesh *m, const Vtx *v, int nv, const uint16_t *i, int ni) { if (!m->gpu) { gpu_mesh_create(m, v, nv, i, ni); return; } upload(m, v, nv, i, ni, GL_STREAM_DRAW); }
void gpu_mesh_free(Mesh *m) { GLuint a = m->vb; if (!m->gpu) return; glDeleteVertexArrays(1, &a); glDeleteBuffers(2, m->gpu); free(m->gpu); }
uint32_t gpu_packn(float x, float y, float z) { return ((uint32_t)(int)lrintf(x * 511) & 1023) | ((uint32_t)(int)lrintf(y * 511) & 1023) << 10 | ((uint32_t)(int)lrintf(z * 511) & 1023) << 20; }
void gpu_frames(Mesh *fr, int nf, const uint8_t *st, int nv, const uint16_t *ix, int ni, const FVtx *f, float ps) {
    GLuint b[3], a; int i; glGenBuffers(3, b); glBindVertexArray(0); glBindBuffer(GL_ARRAY_BUFFER, b[0]); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)nv * nf * 12, f, GL_STATIC_DRAW); glBindBuffer(GL_ARRAY_BUFFER, b[2]); glBufferData(GL_ARRAY_BUFFER, nv * 12, st, GL_STATIC_DRAW);
    for (i = 0; i < nf; i++) { Mesh *m = &fr[i]; GLuint *g = malloc(8); int k; g[0] = b[0]; g[1] = b[1]; m->gpu = g; m->off = i * nv * 12; m->ps = ps; m->nvtx = nv; m->nidx = ni; glGenVertexArrays(1, &a); m->vb = (int)a; glBindVertexArray(a); for (k = 0; k < 4; k++) glEnableVertexAttribArray(k);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, b[1]); if (!i) glBufferData(GL_ELEMENT_ARRAY_BUFFER, ni * 2, ix, GL_STATIC_DRAW); glBindBuffer(GL_ARRAY_BUFFER, b[0]); glVertexAttribPointer(0, 3, GL_SHORT, 0, 12, (void *)(size_t)m->off); glVertexAttribPointer(1, 4, GL_INT_2_10_10_10_REV, 1, 12, (void *)(size_t)(m->off + 8)); glBindBuffer(GL_ARRAY_BUFFER, b[2]); glVertexAttribPointer(2, 2, GL_FLOAT, 0, 12, (void *)0); glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, 1, 12, (void *)8); }
}
static GLuint mktex(int fmt, int w, int h, GLenum f, GLenum t, int lin) { GLuint x; glGenTextures(1, &x); glBindTexture(GL_TEXTURE_2D, x); glTexImage2D(GL_TEXTURE_2D, 0, fmt, w, h, 0, f, t, 0); tparam(GL_TEXTURE_2D, lin ? GL_LINEAR : GL_NEAREST, lin ? GL_LINEAR : GL_NEAREST, GL_CLAMP_TO_EDGE); return x; }
static GLuint mkfbo(GLuint t) { GLuint f; glGenFramebuffers(1, &f); glBindFramebuffer(GL_FRAMEBUFFER, f); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, t, 0); return f; }
static View3 views[4]; static int nviews; static M4 vproj[4];
static int curq = -1;
void gpu_frame_begin(int w, int h) {
    int i, nq = curq != r_quality; if (nq) {
        curq = r_quality; shsize = curq > 1 ? 2048 : 1024; msaa = curq > 1 ? 4 : curq ? 2 : 0;
        glBindTexture(GL_TEXTURE_2D_ARRAY, shtex); glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_DEPTH_COMPONENT24, shsize, shsize, NC, 0, GL_DEPTH_COMPONENT, GL_FLOAT, 0); tparam(GL_TEXTURE_2D_ARRAY, GL_LINEAR, GL_LINEAR, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE); glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_COMPARE_FUNC, GL_LEQUAL);
    }
    if (nq || w != W || h != H) {      /* sizes change only from the settings menu; old targets are released */
        if (W) { glDeleteTextures(1, &htex); glDeleteTextures(1, &dtex); glDeleteTextures(2, aotex); glDeleteTextures(6, btex); glDeleteFramebuffers(1, &hfbo); glDeleteFramebuffers(2, aofbo); glDeleteFramebuffers(6, bfbo); }
        W = w; H = h; if (!msfbo) { glGenFramebuffers(1, &msfbo); glGenRenderbuffers(1, &mscol); glGenRenderbuffers(1, &msdep); }
        glBindRenderbuffer(GL_RENDERBUFFER, mscol); glRenderbufferStorageMultisample(GL_RENDERBUFFER, msaa, GL_RGBA16F, w, h); glBindRenderbuffer(GL_RENDERBUFFER, msdep); glRenderbufferStorageMultisample(GL_RENDERBUFFER, msaa, GL_DEPTH_COMPONENT24, w, h);
        glBindFramebuffer(GL_FRAMEBUFFER, msfbo); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, mscol); glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, msdep); if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) fprintf(stderr, "ms fbo incomplete\n");
        htex = mktex(GL_RGBA16F, w, h, GL_RGBA, GL_HALF_FLOAT, 1); dtex = mktex(GL_DEPTH_COMPONENT24, w, h, GL_DEPTH_COMPONENT, GL_FLOAT, 0); hfbo = mkfbo(htex); glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, dtex, 0);
        for (i = 0; i < 2; i++) { aotex[i] = mktex(GL_RG8, w / 2, h / 2, GL_RG, GL_UNSIGNED_BYTE, 1); aofbo[i] = mkfbo(aotex[i]); }
        for (i = 0; i < 6; i++) { bw[i] = w >> (i + 1); bh[i] = h >> (i + 1); btex[i] = mktex(GL_R11F_G11F_B10F, bw[i], bh[i], GL_RGB, GL_FLOAT, 1); bfbo[i] = mkfbo(btex[i]); }
    }
    nviews = 0; glBindFramebuffer(GL_FRAMEBUFFER, msfbo); glViewport(0, 0, w, h); glDisable(GL_SCISSOR_TEST); glDepthMask(1); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
}
static int uPS; static float lastps;
#ifdef GPU_STATS
static int stat_n[4], stat_t[4], stat_pass, stat_f;      /* draws and triangles: three shadow slices, colour */
#endif
static void geo(const Item3 *t, int uB, int lo) {
    const Mesh *m = lo ? t->lo : t->mesh, *q = t->mesh2; int first = lo ? t->lfirst : t->first, count = lo ? t->lcount : t->count; float ps = m->ps > 0 ? m->ps : 1; glBindVertexArray(m->vb);
    if (q) { glBindBuffer(GL_ARRAY_BUFFER, ((GLuint *)q->gpu)[0]); glEnableVertexAttribArray(4); glEnableVertexAttribArray(5); if (q->ps > 0) { glVertexAttribPointer(4, 3, GL_SHORT, 0, 12, (void *)(size_t)q->off); glVertexAttribPointer(5, 4, GL_INT_2_10_10_10_REV, 1, 12, (void *)(size_t)(q->off + 8)); } else { glVertexAttribPointer(4, 3, GL_FLOAT, 0, 32, (void *)0); glVertexAttribPointer(5, 4, GL_SHORT, 1, 32, (void *)12); } }
    else { glDisableVertexAttribArray(4); glDisableVertexAttribArray(5); } if (ps != lastps) { lastps = ps; glUniform1f(uPS, ps); } glUniform1f(uB, q ? t->blend : 0);
#ifdef GPU_STATS
    stat_n[stat_pass]++; stat_t[stat_pass] += count / 3; { void r_stats(const Item3 *, int); if (stat_pass == 3) r_stats(t, count); }
#endif
    glDrawElements(GL_TRIANGLES, count, GL_UNSIGNED_SHORT, (void *)(size_t)(first * 2));
}
static float pl[6][4];
static void planes(const M4 *m) { int i, k; for (i = 0; i < 6; i++) { float s = i & 1 ? -1 : 1, l; int r = i / 2; for (k = 0; k < 4; k++) pl[i][k] = m->m[k * 4 + 3] + s * m->m[k * 4 + r]; l = sqrtf(pl[i][0] * pl[i][0] + pl[i][1] * pl[i][1] + pl[i][2] * pl[i][2]); for (k = 0; k < 4; k++) pl[i][k] /= l; } }
static int vis(const Item3 *t, int np) { int i; for (i = 0; i < np; i++) if (pl[i][0] * t->x + pl[i][1] * t->y + pl[i][2] * t->z + pl[i][3] < -t->rad) return 0; return 1; }
static int order[6000]; static float okey[6000]; static int cmp(const void *a, const void *b) { float x = okey[*(int *)a], y = okey[*(int *)b]; return x < y ? -1 : x > y; }
static void common(GLuint p, const View3 *v) { glUniform1f(U(p, "uSkyG"), r_sky.gain > 0 ? r_sky.gain : 1); glUniform1i(U(p, "uSky"), 3); glUniform2f(U(p, "uRot"), r_sky.rc, r_sky.rs); glUniform3f(U(p, "uSun"), r_sky.sun.x, r_sky.sun.y, r_sky.sun.z); glUniform3f(U(p, "uSunC"), r_sky.suncol.x, r_sky.suncol.y, r_sky.suncol.z); glUniform3f(U(p, "uFog"), r_env.fogcol.x, r_env.fogcol.y, r_env.fogcol.z); glUniform3f(U(p, "uGnd"), r_sky.ground.x, r_sky.ground.y, r_sky.ground.z); glUniform3f(U(p, "uEye"), v->eye.x, v->eye.y, v->eye.z); glUniform4f(U(p, "uFogP"), r_env.fog_density, r_env.fog_height, 0, 0); glUniform3f(U(p, "uFogQ"), r_env.low[0], r_env.low[1], r_env.low[2]); glUniform3fv(U(p, "uSH"), 9, &r_sky.sh[0].x); }
void gpu_view(const View3 *v, const Item3 *it, int n) {
    int c, i, k, no = 0; M4 sm[NC], vw = m_look(v->eye, v->at, v->up), pr = m_persp(v->fovy, (float)v->w / v->h, v->znear, v->zfar), vp = m_mul(pr, vw); float shr[NC][3]; static const float mul[NC] = {1, 4, 18}; int gy = H - v->y - v->h; v3 f = vnorm(vsub(v->at, v->eye));
    if (nviews < 4) { views[nviews] = *v; vproj[nviews++] = pr; }
    glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LEQUAL); glDepthMask(1); glDisable(GL_BLEND); glDisable(GL_CULL_FACE);
    /* ---- shadows ---- */
    glUseProgram(pshadow); uPS = U(pshadow, "uPS"); lastps = -1; glUniform1i(U(pshadow, "uAlb"), 0); glUniform4f(U(pshadow, "uWind"), r_env.wind, r_env.time, 0, 0); { int uB = U(pshadow, "uBl"), uM = U(pshadow, "uM"), uUV = U(pshadow, "uUV"), uF = U(pshadow, "uF"); glActiveTexture(GL_TEXTURE0); glBindFramebuffer(GL_FRAMEBUFFER, shfbo); glViewport(0, 0, shsize, shsize); glEnable(GL_POLYGON_OFFSET_FILL); glPolygonOffset(1.1f, 2); glDrawBuffer(GL_NONE); glReadBuffer(GL_NONE);
    for (c = 0; c < NC; c++) {
#ifdef GPU_STATS
        stat_pass = c;
#endif
        float r = v->shadow_r * mul[c], texel = 2 * r / shsize, dep = r + 160; v3 ctr = c ? vadd(v->focus, vmul(V(f.x, 0, f.z), r * .55f)) : v->focus, up = fabsf(r_sky.sun.y) > .98f ? V(1, 0, 0) : V(0, 1, 0); M4 lv = m_look(vmul(r_sky.sun, 1), V(0, 0, 0), up); v3 q = m_dir(&lv, ctr); q.x = floorf(q.x / texel) * texel; q.y = floorf(q.y / texel) * texel; lv.m[12] = -q.x; lv.m[13] = -q.y; lv.m[14] = -q.z; sm[c] = m_mul(m_ortho(-r, r, -r, r, -dep, dep), lv); shr[c][0] = 2 * r; shr[c][1] = 2 * dep; shr[c][2] = texel;
        glFramebufferTextureLayer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, shtex, 0, c); glClear(GL_DEPTH_BUFFER_BIT); glUniformMatrix4fv(U(pshadow, "uVP"), 1, 0, sm[c].m); planes(&sm[c]);
        for (i = 0; i < n; i++) { const Item3 *t = &it[i]; int fl = t->mtl->flags; if (fl & (MF_NOSHADOW | MF_BLEND | MF_GLASS) || !vis(t, 4) || (c == 2 && t->rad < 4 * texel)) continue; glUniformMatrix4fv(uM, 1, 0, t->m.m); glUniform1i(uF, fl); glUniform1f(uUV, t->mtl->uvscale); if (fl & MF_CUTOUT) glBindTexture(GL_TEXTURE_2D, t->mtl->albedo.id); geo(t, uB, t->lo && (c || r_far(t, v))); }
    } glDisable(GL_POLYGON_OFFSET_FILL);
#ifdef GPU_STATS
    stat_pass = 3;
#endif
     }
    /* ---- colour ---- */
    glBindFramebuffer(GL_FRAMEBUFFER, msfbo); glViewport(v->x, gy, v->w, v->h); glEnable(GL_SCISSOR_TEST); glScissor(v->x, gy, v->w, v->h); if (nviews > 1) glClear(GL_DEPTH_BUFFER_BIT); planes(&vp);
    glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, r_sky.tex.id); glActiveTexture(GL_TEXTURE0 + 6); glBindTexture(GL_TEXTURE_2D_ARRAY, shtex); glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D_ARRAY, shtex);
    glUseProgram(plit); uPS = U(plit, "uPS"); lastps = -1; common(plit, v); glUniform1i(U(plit, "uAlb"), 0); glUniform1i(U(plit, "uNrm"), 1); glUniform1i(U(plit, "uSh"), 2); glUniform1i(U(plit, "uAl2"), 4); glUniform1i(U(plit, "uNr2"), 5); glUniform1f(U(plit, "uTime"), r_env.time); glUniform1f(U(plit, "uCl"), r_env.clouds); glUniform4f(U(plit, "uDust"), r_env.dust[0], r_env.dust[1], r_env.dust[2], r_env.dust[3]); glUniform4f(U(plit, "uWind"), r_env.wind, r_env.time, 0, 0); glUniformMatrix4fv(U(plit, "uVP"), 1, 0, vp.m); glUniformMatrix4fv(U(plit, "uSM"), NC, 0, sm[0].m); glUniform3fv(U(plit, "uShR"), NC, shr[0]); glUniform1i(U(plit, "uShD"), 6); glUniform1f(U(plit, "uSoft"), r_env.soft > 0 ? r_env.soft : 1); glUniform1i(U(plit, "uNB"), r_nbody); if (r_nbody) glUniform4fv(U(plit, "uBd"), r_nbody, &r_body[0].x); { int q, no_ = r_nocc > 4 ? 4 : r_nocc; float om[4][16], oh[4][4]; for (q = 0; q < no_; q++) { memcpy(om[q], r_occ[q].inv.m, 64); oh[q][0] = r_occ[q].hl; oh[q][1] = r_occ[q].hw; oh[q][2] = r_occ[q].clear; oh[q][3] = r_occ[q].top; } glUniform1i(U(plit, "uNO"), no_); if (no_) { glUniformMatrix4fv(U(plit, "uOM"), no_, 0, om[0]); glUniform4fv(U(plit, "uOH"), no_, oh[0]); } }
    { float a[8][4], b[8][4], d[8][4]; for (i = 0; i < r_nlights; i++) { Light3 *l = &r_lights[i]; a[i][0] = l->p.x; a[i][1] = l->p.y; a[i][2] = l->p.z; a[i][3] = l->r; b[i][0] = l->c.x; b[i][1] = l->c.y; b[i][2] = l->c.z; b[i][3] = 0; d[i][0] = l->d.x; d[i][1] = l->d.y; d[i][2] = l->d.z; d[i][3] = l->cone; } glUniform1i(U(plit, "uNL"), r_nlights); if (r_nlights) { glUniform4fv(U(plit, "uLP"), r_nlights, a[0]); glUniform4fv(U(plit, "uLC"), r_nlights, b[0]); glUniform4fv(U(plit, "uLD"), r_nlights, d[0]); } }
    for (i = 0; i < n; i++) if (!it[i].hid && vis(&it[i], 6)) { v3 d = V(it[i].x - v->eye.x, it[i].y - v->eye.y, it[i].z - v->eye.z); int fl = it[i].mtl->flags; float ds = vdot(d, d); order[no++] = i; okey[i] = fl & (MF_GLASS | MF_BLEND) ? 2e9f - ds : fl & MF_CUTOUT ? 1e8f + ds : ds; }
    qsort(order, no, sizeof(int), cmp);
    { int uB = U(plit, "uBl"), uM = U(plit, "uM"), uUV = U(plit, "uUV"), uF = U(plit, "uF"), uT = U(plit, "uTint"), uMt = U(plit, "uMat"), sky = 0, mode = -1; const Mtl *last = 0;
      for (k = 0; k <= no; k++) {
        const Item3 *t = k < no ? &it[order[k]] : 0; int fl = t ? t->mtl->flags : 0, tr = !t || (fl & (MF_GLASS | MF_BLEND));
        if (tr && !sky) { sky = 1; glUseProgram(psky); common(psky, v); { v3 s = vnorm(vcross(f, v->up)), u = vcross(s, f); float ty = tanf(v->fovy / 2), tx = ty * v->w / v->h; s = vmul(s, tx); u = vmul(u, ty); glUniform3f(U(psky, "uX"), s.x, s.y, s.z); glUniform3f(U(psky, "uY"), u.x, u.y, u.z); glUniform3f(U(psky, "uZ"), f.x, f.y, f.z); } glDisable(0x809E); glDisable(GL_CULL_FACE); glDepthMask(0); glDepthRange(1, 1); glBindVertexArray(vao0); glDrawArrays(GL_TRIANGLES, 0, 3); glDepthRange(0, 1); glUseProgram(plit); mode = -1; }
        if (!t) break;
        { int m = tr ? 2 : fl & MF_CUTOUT ? 1 : fl & MF_TWOSIDED ? 3 : 0; if (m != mode) { mode = m; if (m == 2) { glEnable(GL_BLEND); glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA); glDepthMask(0); } else { glDisable(GL_BLEND); glDepthMask(1); } if (m == 1 && msaa) glEnable(0x809E); else glDisable(0x809E); if (m == 0 || (m == 2)) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE); } }
        if (t->mtl != last) { last = t->mtl; glUniform1f(uUV, last->uvscale); glUniform1i(uF, fl); glUniform4f(uMt, last->rough, 2.0f, last->bump, 0); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, last->albedo.id); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, last->normal.id); if (fl & MF_SPLAT) { glUniform1f(U(plit, "uUV2"), last->uv2); glActiveTexture(GL_TEXTURE0 + 4); glBindTexture(GL_TEXTURE_2D, last->blend.id); glActiveTexture(GL_TEXTURE0 + 5); glBindTexture(GL_TEXTURE_2D, last->blendn.id); } }
        glUniform4f(uT, t->tint[0] * last->tint[0], t->tint[1] * last->tint[1], t->tint[2] * last->tint[2], t->tint[3] * (fl & MF_GLASS ? (last->bump > 0 ? last->bump : .55f) : 1)); glUniformMatrix4fv(uM, 1, 0, t->m.m); geo(t, uB, r_far(t, v));
      } }
    glDepthMask(1); glDisable(GL_BLEND); glDisable(GL_CULL_FACE); glDisable(0x809E); glDisable(GL_SCISSOR_TEST);
}
static void tri(void) { glBindVertexArray(vao0); glDrawArrays(GL_TRIANGLES, 0, 3); }
void gpu_frame_end(const uint32_t *ui, int uw, int uh) {
#ifdef GPU_STATS
    { void r_stats(const Item3 *, int); r_stats(0, 0); } if (++stat_f) printf("draws %d %d %d colour %d, thousand triangles %d %d %d colour %d\n", stat_n[0], stat_n[1], stat_n[2], stat_n[3], stat_t[0] / 1000, stat_t[1] / 1000, stat_t[2] / 1000, stat_t[3] / 1000); memset(stat_n, 0, sizeof stat_n); memset(stat_t, 0, sizeof stat_t);
#endif
    int i, ww, wh, dw, dh; glDisable(GL_DEPTH_TEST); glDisable(GL_BLEND); glDisable(GL_CULL_FACE);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, msfbo); glBindFramebuffer(GL_DRAW_FRAMEBUFFER, hfbo); glBlitFramebuffer(0, 0, W, H, 0, 0, W, H, GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT, GL_NEAREST);
    glUseProgram(pssao); glUniform1i(U(pssao, "uD"), 0); glUniform1i(U(pssao, "uA"), 1); glUniform2f(U(pssao, "uPx"), 2.f / W, 2.f / H); glBindFramebuffer(GL_FRAMEBUFFER, aofbo[0]); glViewport(0, 0, W / 2, H / 2); glClearColor(1, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); glBindFramebuffer(GL_FRAMEBUFFER, aofbo[1]); glClear(GL_COLOR_BUFFER_BIT); glEnable(GL_SCISSOR_TEST);
    if (r_quality > 0) for (i = 0; i < nviews; i++) { View3 *v = &views[i]; float *m = vproj[i].m; int gy = H - v->y - v->h, p; /* linear z = B/(ndc+A) */ glUniform4f(U(pssao, "uPr"), 1 / m[0], 1 / m[5], m[10], m[14]); glUniform4f(U(pssao, "uRc"), (float)v->x / W, (float)gy / H, (float)v->w / W, (float)v->h / H); { v3 f = vnorm(vsub(v->at, v->eye)), rt = vnorm(vcross(f, v->up)), up = vcross(rt, f); float d = vdot(r_sky.sun, f), a = d > .05f ? vdot(r_sky.sun, rt) / d * m[0] : 0, b = d > .05f ? vdot(r_sky.sun, up) / d * m[5] : 0, k = d > .05f ? r_env.shafts * fminf(1, fmaxf(0, (1.6f - fmaxf(fabsf(a), fabsf(b))) / .6f)) : 0; glUniform4f(U(pssao, "uSS"), (v->x + (a * .5f + .5f) * v->w) / W, (gy + (b * .5f + .5f) * v->h) / H, k, (float)v->w / v->h); } glScissor(v->x / 2, gy / 2, v->w / 2, v->h / 2); for (p = 0; p < 2; p++) { glBindFramebuffer(GL_FRAMEBUFFER, aofbo[p]); glUniform1i(U(pssao, "uMode"), p); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, aotex[0]); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, dtex); tri(); } }
    glDisable(GL_SCISSOR_TEST); glActiveTexture(GL_TEXTURE0); glUseProgram(pbloom); glUniform1i(U(pbloom, "uA"), 0); glUniform1i(U(pbloom, "uMode"), 0);
    for (i = 0; i < 6; i++) { glBindFramebuffer(GL_FRAMEBUFFER, bfbo[i]); glViewport(0, 0, bw[i], bh[i]); glUniform2f(U(pbloom, "uPx"), 1.f / (i ? bw[i - 1] : W), 1.f / (i ? bh[i - 1] : H)); glBindTexture(GL_TEXTURE_2D, i ? btex[i - 1] : htex); tri(); }
    glUniform1i(U(pbloom, "uMode"), 1); glEnable(GL_BLEND); glBlendFunc(0x8001, 0x8002); { PFNGLBLENDCOLORPROC bc = (PFNGLBLENDCOLORPROC)SDL_GL_GetProcAddress("glBlendColor"); bc(.6f, .6f, .6f, .6f); }
    for (i = 4; i >= 0; i--) { glBindFramebuffer(GL_FRAMEBUFFER, bfbo[i]); glViewport(0, 0, bw[i], bh[i]); glUniform2f(U(pbloom, "uPx"), 1.f / bw[i + 1], 1.f / bh[i + 1]); glBindTexture(GL_TEXTURE_2D, btex[i + 1]); tri(); }
    glDisable(GL_BLEND); glBindFramebuffer(GL_FRAMEBUFFER, 0); SDL_GL_GetDrawableSize(win, &ww, &wh); glViewport(0, 0, ww, wh); glClearColor(0, 0, 0, 1); glClear(GL_COLOR_BUFFER_BIT); dw = ww; dh = ww * H / W; if (dh > wh) { dh = wh; dw = wh * W / H; } glViewport((ww - dw) / 2, (wh - dh) / 2, dw, dh);
    glUseProgram(ppost); glUniform1i(U(ppost, "uA"), 0); glUniform1i(U(ppost, "uB"), 1); glUniform1i(U(ppost, "uAO"), 2); glUniform3f(U(ppost, "uSC"), r_sky.suncol.x * .16f, r_sky.suncol.y * .16f, r_sky.suncol.z * .16f); glUniform4f(U(ppost, "uP"), r_env.exposure, r_env.bloom, r_env.sat, 0); glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, btex[0]); glActiveTexture(GL_TEXTURE2); glBindTexture(GL_TEXTURE_2D, aotex[1]); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, htex); tri();
    if (ui) { glBindTexture(GL_TEXTURE_2D, uitex); if (uw != uiw || uh != uih) { uiw = uw; uih = uh; glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, uw, uh, 0, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, ui); tparam(GL_TEXTURE_2D, GL_LINEAR, GL_LINEAR, GL_CLAMP_TO_EDGE); } else glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, uw, uh, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, ui); glUseProgram(pui); glUniform1i(U(pui, "uA"), 0); glEnable(GL_BLEND); glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA); tri(); glDisable(GL_BLEND); }
}
void gpu_read(uint32_t *px) { int ww, wh, y; SDL_GL_GetDrawableSize(win, &ww, &wh); uint32_t *t = malloc(ww * wh * 4); glReadPixels(0, 0, ww, wh, GL_BGRA, GL_UNSIGNED_INT_8_8_8_8_REV, t); for (y = 0; y < wh; y++) memcpy(px + y * ww, t + (wh - 1 - y) * ww, ww * 4); free(t); }
