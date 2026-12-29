# Critic 03: shadows and lighting, round 1

Tested on the frozen snapshot, in the viewer plus my own scene (car, 5 m and 2 m posts, dunes). `hills` does not use this renderer yet, so nothing here was checked in play. Lines are in `platform/gpu_gl.c`. All fixes marked **T** were built and rendered: `c03/shadows.patch` (applies to the snapshot; merge by hand on the live tree, where some hunks fail).

| Condition | Result |
|---|---|
| Attached shadow on everything | FAIL (1, 2) |
| No shimmer | FAIL (3) |
| Detail inside shade | pass: darkest 1% of shaded ground is luma 13-28 |
| Direction matches sun | FAIL: golden, pink (4) |
| No burnt whites or lost darks | pass: at most 0.52% white pixels, 0% black |

## Defects, worst first

1. **Cars float.** Ground under the car is as bright as open shade (ratio 1.20 day, 0.92 snow). **T**: `carocc()` gives 0.30 and 0.18. Call per car: `r_occ[r_nocc++]` = inverse matrix, half length, half width, clearance, height. Also works with SSAO off, and in `dusk`, where the sun is too weak to cast any shadow.
2. **Small things lose shadows about 31 m ahead** (with `shadow_r` 5) (line 132, `rad < 1.2f`): people, signs, barrels. **T**: `t->rad < 4 * texel`.
3. **Edges crawl.** Texel snapping is good, but the random per-pixel rotation (line 38) makes edges change 7.5/255 per 1 cm camera step. **T**: fixed 16-tap disc, 0.8/255.
4. **Two suns.** Shadow direction is 11° from the painted sun in `golden` and 20° in `pink` (`bake_tex.py` 70-71), and a second disc is drawn. **T**: golden `sun -0.63785 0.20791 -0.74157`, pink `sun -0.59410 0.20791 -0.77705`, both `disc 0 0 0`.
5. **Shadow length jumps between cascades** (line 39, offsets up to 0.8 m). A 5 m post at golden: 16.5, 15.9, 14.1 m. **T**: texel-sized offset, receiver-plane bias and blended borders: 16.7, 16.6, 15.9 m. No acne seen on dunes or car.
6. **SSAO stripes** across flat ground, 7-9% dark (line 63). Half-resolution samples land on texel borders. **T**: `sn()`, stripes gone.
7. **`night` is daylight**; `r_env.night` is never read. **T**: scale sky, SH, horizon and ground by (.035,.05,.09), suncol (.10,.13,.20). It came out slightly dark; try exposure 1.5 (not tested).
8. **Fog too thin.** At density .0012 the ground is only half fogged at 600 m. Set `fog_density = 2.4 / zfar`: the horizon step falls from 30 to 9 (golden).
9. **White dots along sills**: vN extrapolates at MSAA edges. **T**: `centroid` on vN dims them.
10. `skyl` (line 33) uses `smoothstep` with reversed edges, which GLSL leaves undefined. Use `1.0-smoothstep(lo,hi,x)`. Sky gradients also show DXT1 rings; add noise before encoding (not tested).

## PC upgrades (software renderer: +1.5% frame time)

Contact hardening. Bind the shadow array again on unit 4 with a sampler that has compare off. `uShR` = map width m, depth range m, texel m:

```glsl
float shc(int c,vec3 p,vec3 n,float nl,out float w){ vec3 R=uShR[c];
 vec3 s=(uSM[c]*vec4(p+n*(.008+R.z*(.6+1.4*(1.0-nl))),1.0)).xyz*.5+.5;
 vec2 e=abs(s.xy-.5); w=clamp((.492-max(e.x,e.y))*12.0,0.0,1.0); if(w<=0.0) return 1.0;
 vec2 gr=vec2(dot(vec3(uSM[c][0][0],uSM[c][1][0],uSM[c][2][0]),n),dot(vec3(uSM[c][0][1],uSM[c][1][1],uSM[c][2][1]),n))*R.x*R.x*.5/(max(nl,.2)*R.y);
 float z=min(s.z,1.0)-1.2*R.z/R.y,sr=max(.09,2.0*R.z)/R.x,zb=0.0,nb=0.0;
 for(int i=0;i<6;i++){ float k=sqrt((float(i)+.5)/6.0)*sr,b=float(i)*2.39996; vec2 o=vec2(cos(b),sin(b))*k; float d=texture(uShD,vec3(s.xy+o,float(c))).r; if(d<z+dot(o,gr)){ zb+=z-d; nb+=1.0; } }
 if(nb<.5) return 1.0;
 float rad=clamp(zb/nb*R.y*.011,1.1*R.z,max(.09,2.0*R.z))/R.x,r=0.0;
 for(int i=0;i<16;i++){ float k=sqrt((float(i)+.5)/16.0)*rad,b=float(i)*2.39996; vec2 o=vec2(cos(b),sin(b))*k; r+=texture(uSh,vec4(s.xy+o,float(c),z+dot(o,gr))); }
 return r/16.0; }
// shadow(): for c in 0..2 { s=shc(c,p,n,nl,w); o+=l*w*s; l*=1.0-w; } return o+l;
```

Car occlusion, multiplied into `ao`. `uOH` = half length, half width, clearance, height:

```glsl
float carocc(vec3 p,vec3 n){ float o=1.0; for(int i=0;i<uNO;i++){ vec3 q=(uOM[i]*vec4(p,1.0)).xyz; vec4 h=uOH[i];
 vec2 d=abs(q.xz)-h.xy; float t=max(d.x,d.y),m=length(max(d,0.0)); if(m>3.0) continue;
 float k=t<0.0?1.0-.5*(1.0+t/sqrt(t*t+h.z*h.z)):.5*(1.0-m/sqrt(m*m+h.w*h.w*.25));
 o*=1.0-.8*k*(1.0-smoothstep(h.z*.5,h.z+.12,q.y))*clamp(n.y*.5+.6,0.0,1.0); } return o; }
```

Low dust layer: add `hfog(.004,4.0,uEye.y-ground,r.y*d,d)` to `od`:

```glsl
float hfog(float k,float hk,float y,float dy,float d){ float t=dy/hk; return k*exp(-clamp(y/hk,-2.0,30.0))*d*(abs(t)>1e-3?(1.0-exp(-max(t,-20.0)))/t:1.0); }
```

Dust on paint: amount = 1 - paint tint alpha, so no new API. `vn` is value noise, `vO` the model position. Fade clear coat by `1.0-.93*du`:

```glsl
du=clamp(k*((1.0-smoothstep(.2,.95,vO.y))*1.1+max(g.y,0.0)*.45)*(.35+1.1*q),0.0,.92);
alb=mix(alb,vec3(.36,.27,.18),du); rough=mix(rough,.95,du);
```

Sun shafts: 20 depth taps toward the sun, stored in a green channel of the AO target (`RG8`), so no new pass. Strength 0.8. The effect is subtle; higher values wash out the car. Code is in the patch.

## PS3 (advice only, no back end to test)

- One 1024 map, 32 m wide, centred ahead of the car: 3.1 cm texels. Keep snapping and the texel-sized offset.
- Four fixed taps with hardware compare (`GCM_TEXTURE_ZFUNC_LEQUAL`). Fade to lit over the last 15%.
- `carocc` for the two nearest cars, on ground and tyres only. It replaces SSAO.
- Fog per vertex. Dust from height only, no noise.
- Drop blocker search, SSAO and shafts; use a glare sprite dimmed by a CPU ray test.

Not checked: split screen, headlights, wind-blown leaves, real GPU timing.

القرار: مرفوض
