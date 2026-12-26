// Offline gradient renderer. No shader or floating point loop runs on the TV.
#include <algorithm>
#include <cmath>
#include <iostream>
#include <cstdlib>
struct RGB {
    double r,g,b;
    RGB operator+(RGB q) const {return {r+q.r,g+q.g,b+q.b};}
    RGB operator*(double v) const {return {r*v,g*v,b*v};}
};
double sq(double a){return a*a;}
double bell(double a,double b=1){return exp(-sq(a/b));}
double pool(double x,double y,double w,double h){return exp(-sq(x/w)-sq(y/h));}
int main(int argc, char **argv){
    int w=1440,h=810;
    int theme=argc==2?atoi(argv[1]):0;
    for(int j=0;j<h;j++)for(int i=0;i<w;i++){
        double x=i/double(w),y=j/double(h);
        double a=0.37+0.41*sin(2.69*x-0.19)+0.15*x;
        double b=0.79-0.41*pow(x,2.64)+0.032*cos(6.6*x);
        double edge=0.72+0.19*sin(x*4.6-1.0)-0.34*x*x;
        double l=0.25+0.29*pool(x-.25,y-.36,.62,.68);
        RGB c=RGB{15,22,57}*l + RGB{5,10,32};
        c=c+RGB{22,46,107}*pool(x-.13,y-.47,.38,.53)+RGB{24,48,94}*pool(x-1.0,y-.58,.36,.62);
        c=c+RGB{14,16,54}*pool(x-.6,y,.6,.44)+RGB{19,12,59}*pool(x-.32,y-.68,.46,.39);
        c=c+RGB{0,60,102}*pool(x+.075,y-.30,.27,.36);
        c=c+RGB{31,64,143}*pool(x-1.1,y-.24,.26,.38);
        c=c+RGB{45,24,99}*pool(x-.84,y-.86,.23,.45);
        c=c+RGB{24,61,129}*pool(x-.30,y-.94,.49,.27);
        double p=(y-a)/(.04+.09*x);
        c=c+RGB{25,97,134}*(bell(p,1.5)*bell(x+.07,.29)*.68);
        c=c+RGB{70,135,180}*(bell(p,.055+.1*x)*bell(x+.06,.22)*.32);
        c=c+RGB{15,65,96}*(bell(p-.34,.44)*bell(x+.065,.31)*.45);
        c=c+RGB{14,25,59}*(bell(y-.48-.29*sin(x*3.52+.29),.07)*bell(x,.32));
        p=(y-b)/.14;
        c=c+RGB{24,86,158}*(bell(p-.2,.76)*bell(x-1.06,.38)*.76);
        c=c+RGB{66,103,176}*(bell(p,.036+.14*(1-x))*bell(x-1.03,.34)*.37);
        c=c+RGB{63,34,108}*(bell(p-1,1.15)*bell(x-1.02,.30)*.78);
        c=c+RGB{17,53,123}*(bell(y-edge,.057)*bell(x-.91,.41)*.55);
        c=c+RGB{5,16,45}*(bell(y-edge-.12,.18)*bell(x-.91,.41));
        c=c*(1-.46*bell(y-1.15,.39)-.11*pool(x-.54,y-.37,.27,.29));
        double r=c.r,g=c.g,bl=c.b;
        if(theme==1)c={.4*r+.033*bl,.73*bl+.24*g,.53*bl+.37*g};
        if(theme==2)c={bl*.93+.28*g,g*.72+sq(g)*.0014,bl*.33+34+34*(1-y)};
        if(theme==3)c={r*.87+g*.27,g*.7+r*.26,.45*bl+.14*r};
        double noise=(rand()/double(RAND_MAX)-.5)*1.35;
        for(double channel:{c.r,c.g,c.b})std::cout.put((unsigned char)std::clamp(channel+.5+noise,0.,255.));
    }
}
