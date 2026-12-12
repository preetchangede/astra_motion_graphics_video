#pragma once
#include "panels.h"
#include "hardware.h"
void Stage::material(Mat& m,V p,V uv,V n,V d,V& e,V& N)const {
    if(m.kind==Cell){siliconCell(*this,m,p,uv,d,n,e,N);return;}
    if(m.kind==Foil){foilMetal(m,p,uv,n,N);return;}
    if(m.kind==Grille||m.kind==Panel){
        float g=m.kind==Grille?m.a:.044f;
        float y=uv.y/g,x=uv.x/(g*1.14f)+.5f*(int(floorf(y))&1);
        float r=sqrtf(sq(fract(x)-.5f)+sq(fract(y)-.5f));
        float a=sm(.274f,.344f,r); m.kind=Black;m.albedo*=.08f+.91f*a;
        m.rough+=.337f*(1-a);N=norm(n+(X*(fract(x)-.5f)+Y*(fract(y)-.5f))*(gl((r-.347f)*21)*.64f));
        e=apricot*(.007f*(1-a)*sm(.61f,.94f,randf(51*int(y+99)+int(x+7676))));
    }
    if(m.kind==Pipe){
        float twist=sin(uv.x*719+uv.y*31.416f)*cos(uv.x*824-uv.y*31.416f);
        if(m.a>0){
            float q=(t-m.a)*.677f-uv.x;
            float glow=gl(q*17)+.24f*g((q-.12f)*6);
            e=mix(apricot,vanilla,m.b)*glow*(.52f+1.71f*pow4(sat(-dot(d,n))))*(.78f+.24f*twist);
        }
        m.albedo*=.79f+.29f*twist;m.kind=Black;m.rough+=.051f*twist;
    }
    if(m.kind==Metal||m.kind==Black){
        float hair=noise(uv.x*14+uv.z*81,uv.y*510+uv.z*19);
        m.albedo*=1+.09f*hair;
        m.rough+=hair*.035f;
    }
}
