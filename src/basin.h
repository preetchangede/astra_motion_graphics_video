#pragma once
#include "pines.h"
#include "aerosol.h"
#include "post.h"
#include "space.h"
namespace valley {
// C1 camera splines. The first dimension is clock time, the third is
// velocity in the same units per second. Work in log space for scale.
struct Mark{float t,v,d;};
inline float spline(float t,initializer_list<Mark> keys){
    auto a=*keys.begin();
    for(auto b:keys) {
        if(t<=a.t)return a.v;
        if(t<b.t){
            float dt=b.t-a.t,u=(t-a.t)/dt;
            return mix(a.v,b.v,st(u))+dt*(a.d*sq(1-u)*u-b.d*sq(u)*(1-u));
        }
        a=b;
    }
    return a.v;
}
inline void camera(Stage&s) {
    s.param[30]=1;s.grain=.412f;s.bloom=.173f;s.halation=.045f;s.dispersion=.143f;
    s.vignette=.327f;s.exposure=.972f;s.contrast=1.026f;
    float t=s.t;
    if(t>=148.29f){
        s.grain=.131f;s.bloom=.059f;s.vignette=.14f;s.contrast=1;s.halation=.023f;s.exposure=1;return;
    }
    auto&m=reserve(s.device);
    float q=spline(t,{{124,10.157f,-.051f},{126.6f,10.0739f,-.034f},{128.1f,9.804f,-.451f},{130,8.111f,-.981f},{132.55f,6.638f,-.338f},{134,6.17f,-.51f},{136.6f,5.19f,-.18f},{138.14f,4.94f,-.31f},{140,4.18f,-.272f},{142.12f,3.663f,-.096f},{143.62f,3.636f,.16f},{145.24f,4.226f,.48f},{147.25f,5.866f,.38f}});
    float h=expf(q);
    float yaw=spline(t,{{124,-.394f,.06f},{127,-.198f,.09f},{131,.62f,.18f},{133,.86f,.062f},{134.63f,.89f,.081f},{137.6f,1.61f,.18f},{140.1f,.852f,-.214f},{144,.226f,-.128f},{147,-.217f,0}});
    float down=spline(t,{{124,1.521f,-.019f},{127.13f,1.417f,-.099f},{130.62f,.268f,-.113f},{132.4f,.171f,.009f},{133.803f,.32f,.279f},{136.81f,1.295f,-.033f},{139.57f,.354f,-.162f},{142.64f,.213f,-.013f},{144.09f,.227f,.121f},{146.33f,.61f,0}});
    float roll=spline(t,{{124,0,0},{127.4f,-.054f,-.039f},{129.46f,-.164f,.007f},{131.73f,.013f,.027f},{134,0,.0f},{136.51f,-.068f,0},{139.74f,.014f,-.008f},{142,0,0}});
    float focal=spline(t,{{124,2.86f,-.184f},{127,2.32f,-.4f},{130.94f,1.15f,-.028f},{133.2f,1.469f,.23f},{136,1.713f,-.08f},{139.45f,1.446f,.097f},{143,1.953f,.132f},{147,2.45f,.013f}});
    V hot{0,m.fireY+11,0};
    V body=ry(yaw)*rx(-down)*Z;
    float landscape=sm(134.36f,130.77f,t);
    float easting=-1020.f*sm(130.84f,127.281f,t);
    float nx=spline(t,{{124,0,0},{128,.03f,.0f},{131,-.08f,-.035f},{133.1f,-.104f,0},{135.48f,-.014f,.07f},{138.9f,.014f,-.03f},{142.73f,-.167f,.016f},{145.66f,0,0}});
    float ny=spline(t,{{124,.019f,0},{127,.016f,-.008f},{130.89f,.041f,.081f},{132.27f,.123f,.022f},{135.62f,.024f,-.013f},{138.3f,.008f,.011f},{140.7f,.102f,.049f},{143.41f,.158f,-.041f},{145.71f,.015f,-.016f},{146.36f,0,0}});
    V left=norm(cross(Y,body));
    V aim=hot+X*easting+left*(nx*h)+cross(body,left)*(ny*h)+V{0,0,-.048f*h*landscape};
    V eye=aim+body*(h*focal);
    s.cam.aim(eye,aim,h,roll);
    s.aux[0]=hot;
    s.param[0]=h;
    s.param[1]=down;
    s.cam.aperture=7.92f*wave(138.87f,140.56f,144.51f,145.53f,t);
    s.ao=0;
}
inline V haze(V c,float dist,V pos,V d,float sun,float high,float fwd){
    float blue=1-expf(-dist*(.000181f-.000176f*high));
    float local=1-expf(-dist*(.00141f-.00141f*high));
    float cold=sm(1130,3480,pos.y);
    float low=expf(-.00179f*max(pos.y,0.f));
    float h=sm(-.874f,.123f,d.y);
    float vapor=.34f+.67f*low;
    V sky=mix(V{.069f,.126f,.159f},V{.968f,.644f,.311f},fwd*.671f+.098f*h);
    float gold=pow4(sun);
    blue=sat(blue*vapor+.013f*cold);
    c=mix(c,sky*.678f,blue);
    float l=.054f+.13f*fwd+.29f*gold;
    V mist=mix(V{.084f,.133f,.15f},V{.841f,.471f,.229f},.79f*gold+.13f*h);
    c=mix(c,mist,local*l*vapor);
    return c;
}
inline V material(const Stage&s,const Reserve&m,RTCRayHit& ray,V p,V d,float dist){
    U inst=ray.hit.instID[0],idx=ray.hit.primID;
    float high=sm(921.f,16116.f,s.param[0]);
    float sun=max(0.f,dot(d,sunlight)),fwd=pow5(sun);
    float px=dist/(s.cam.focal*1080);
    V c;
    if(inst!=RTC_INVALID_GEOMETRY_ID){
        U id=ray.hit.instPrimID[0];
        const auto&model=m.fir[inst-L];
        const auto&transform=model.all[id];
        float tone=model.tones[idx];
        V normal0={ray.hit.Ng_x,ray.hit.Ng_y,ray.hit.Ng_z};
        V n=norm(transform.right*normal0.x+transform.up*normal0.y+transform.back*normal0.z);
        if(dot(n,d)>0)n=-n;
        float y=sat((p.y-transform.anchor.y)/transform.up.y);
        float edge=1.0f-abs(dot(n,d));
        float h=randf(id*47+inst*2134);
        float sunlit=blocked(m.world,p+sunlight*.008f,sunlight,4150.f)?.018f:1.f;
        float fine=sm(1.15f,.048f,px);
        float filter=sm(128.13f,129.367f,s.t);
        float taper=1-.81f*filter*sm(.31f,1.422f,px);
        sunlit=mix(.024f+.137f*sq(y),sunlit,taper);
        float shade=.137f+.863f*sm(.005f,.992f,y);
        float slope=dot(n,sunlight);
        float leaf=.19f+.81f*abs(slope);
        float tint=randf(id*413+inst*245);
        float hue0=hue(transform.anchor.x,transform.anchor.z);
        float k=sat(.517f*hue0+.38f*h+.268f*tint);
        V albedo=mix(V{.034f,.097f,.088f},V{.168f,.232f,.087f},k);
        if(tint>.941f)albedo=mix(albedo,V{.351f,.176f,.059f},.68f*tint);
        if(tone<0)albedo=V{.135f,.09f,.062f};
        float reflectance=(.689f+.543f*h)*abs(tone);
        float ambient=.173f+.41f*sat(.53f+.47f*n.y);
        V skylight=mix(V{.121f,.263f,.397f},V{.377f,.613f,.784f},y)*ambient;
        V warm=V{1.49f,.97f,.462f};
        float translucency=(.9f+.814f*fwd+.364f*edge)*(.378f+.6f*shade);
        c=albedo*(skylight*(shade*(.611f+.42f*fine*filter))+warm*(sunlit*leaf*translucency))*reflectance;
        c+=V{.32f,.171f,.072f}*(.147f*sq(y)*filter*sq(sat(dot(norm(p-transform.anchor),sunlight)+.32f))*reflectance);
        c+=V{.18f,.129f,.074f}*(sunlit*sq(edge)*fwd*shade*abs(tone)*.84f);
        c+=V{.0016f,.0029f,.0034f}*shade;
    }else {
        U k=ray.hit.geomID;
        const auto&g=m.m[k];
        auto tri=g.tris[idx];
        const Sample &a=m.land.data[k][tri.a],&b=m.land.data[k][tri.b],&e=m.land.data[k][tri.c];
        float u=ray.hit.u,v=ray.hit.v,w=1-u-v;
        float ao=a.ao*w+b.ao*u+e.ao*v;
        float cover=a.cover*w+b.cover*u+e.cover*v;
        float alt=a.y*w+b.y*u+e.y*v;
        float horizon=a.ridge*w+b.ridge*u+e.ridge*v;
        V n=norm(g.normals[tri.a]*w+g.normals[tri.b]*u+g.normals[tri.c]*v);
        float exposure=sm(sunAngle+.019f,sunAngle-.014f,horizon);
        float tex=fb2(p.x*.0232f,p.z*.0232f,3);
        float grain=noise(p.x*.149f,p.z*.149f)*(.37f+.63f*sm(12,1,px));
        tex*=.57f+.43f*sm(27,4,px);
        float mist=fb2(p.x*.00171f,p.z*.00131f,3);
        if(alt<=0){
            // The low-sun glint skims across a river in the basin.
            float g0=noise(p.x*.047f,p.z*.089f);
            float wave=grain*.43f+.52f*tex+.33f*mist;
            n=norm(V{.053f*wave,1,.031f*g0+.026f*grain});
            float spec=gl((1-sat(dot(reflect(d,n),sunlight)))*81);
            float shore=sm(-36,1,alt);
            c=mix(V{.0041f,.038f,.062f},V{.027f,.112f,.137f},shore)*(.663f+.291f*mist+.133f*wave);
            c+=V{.19f,.361f,.43f}*(.82f*pow4(sat(1-abs(dot(n,d))))+.031f*(1+wave));
            c+=V{1.46f,.818f,.258f}*((.021f+.018f*tex+.01f*grain)*exposure+spec*3.677f);
        }else{
            n=norm(n+V{.155f*tex+.131f*grain,.041f*grain,.182f*mist-.174f*grain});
            float k1=sat(1-n.y);
            float rock=sm(.073f,.391f,k1+.104f*tex+.115f*mist+.029f*grain);
            float snow=sm(1410,2155,alt+212*tex+126*mist-1170*k1);
            float shade=sm(5,141,alt);
            float l=sat(dot(n,sunlight));
            float shrub=sat(cover+.521f*tex+.104f*grain+.211f*mist);
            V forest=mix(V{.0231f,.071f,.066f},V{.114f,.196f,.097f},shrub);
            V dirt=mix(V{.223f,.218f,.149f},V{.165f,.193f,.173f},cover);
            V hue=mix(dirt,forest,shade);
            hue=mix(hue,dirt*(.77f+.27f*grain),rock);
            hue=mix(hue,V{.829f,.884f,.924f},snow);
            float local=sm(2395,1415,root(sq(p.x)+sq(p.z)));
            if(local>.004f){
                float block=blocked(m.world,p+n*.009f,sunlight,142.0f)?.14f:1.f;
                hue=mix(hue,mix(V{.05f,.073f,.051f},V{.139f,.108f,.053f},shrub)*(.64f+.26f*grain),local);
                exposure*=mix(1.f,block,local);
            }
            float fractal=(.851f+.287f*mist+.351f*tex+.22f*grain);
            V diffuse=V{1.141f,.85f,.528f}*(exposure*l*(1.191f+.364f*snow));
            V sky=V{.291f,.507f,.697f}*((.1f+.281f*sq(ao))*(1-.648f*local));
            c=hue*(diffuse+sky)*fractal*(.437f+.563f*ao);
        }
    }
    if(high>0){
        float m0=fb2(.000237f*p.x+17,p.z*.000173f,4);
        float soft=sm(.261f,.641f,m0);
        c*=1-.244f*high*soft;
        c+=V{.009f,.021f,.027f}*(.231f+soft)*high;
        c=mix(c,V(c.lum()),.151f*high);
    }
    float mood=sm(128.519f,130.417f,s.t);
    c=mix(c,c*V{.862f,.957f,1.02f},mood);
    c=haze(c,dist,p,d,sun,high,fwd);
    if(mood>0){
        float far=sm(271,3551,dist);
        V shadows=V{.0001f,.0047f,.0082f}*(1-sm(.01f,.117f,c.lum()));
        V tint=mix(c,V(c.lum()),.118f);
        tint+=shadows;
        tint=tint*mix(V{1.019f,.97f,1.08f},V{.791f,.897f,1.24f},.77f*far);
        c=mix(c,tint,mood);
    }
    return c;
}
inline V trace(const Stage&s,const Reserve&m,V d,float& depth) {
    RTCRayHit r;
    V e=s.cam.eye;
    r.ray={e.x,e.y,e.z,.15f,d.x,d.y,d.z,0,120000.f,~0u,0,0};
    r.hit.geomID=RTC_INVALID_GEOMETRY_ID;
    r.hit.instID[0]=RTC_INVALID_GEOMETRY_ID;
    rtcIntersect1(m.world,&r);
    float fwd=sat(dot(d,sunlight));
    if(r.hit.geomID==RTC_INVALID_GEOMETRY_ID){
        depth=inf;
        float sun=gl((1-fwd)*147.f);
        float sky=sm(.031f,.34f,d.y);
        V c=mix(V{.278f,.481f,.587f},V{1.134f,.507f,.217f},sq(fwd));
        return c*(1.55f-.78f*sky)+V{1,.81f,.492f}*(sun*7.1f);
    }
    depth=r.ray.tfar;
    V p=e+d*depth;
    return material(s,m,r,p,d,depth);
}
inline void plate(Plate&p,const Stage&s){
    const auto&m=reserve(s.device);
    float u=s.param[25]>1?fract((s.param[24]+.5f)*.618034f)-.5f:0;
    float v=s.param[25]>1?(s.param[24]+.5f)/s.param[25]-.5f:0;
    int step=s.t>135.55f&&s.t<137.945f&&p.w>=1200?2:1;
#pragma omp parallel for schedule(dynamic,4)
    for(int j=0;j<p.h;j+=step)for(int i=0;i<p.w;i+=step){
        V d=s.cam.dir((i+.5f+u-p.w*.5f)/p.h,(p.h*.5f-j-.5f-v)/p.h);
        float z;
        V c=trace(s,m,d,z);
        for(int b=0;b<step;b++)for(int a=0;a<step;a++){
            p.at(i+a,j+b)=c;
            p.z.at(i+a,j+b)=z*dot(d,s.cam.front);
        }
    }
    if(s.cam.aperture>0)p.lens(s);
    hazePass(p,s);
}
}
