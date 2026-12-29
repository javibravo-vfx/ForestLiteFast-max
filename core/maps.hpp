#pragma once
#include "biomes.hpp"
namespace flf {
struct Field {
  int kind = 0;
  double size = 3, angle = 0, x = 0, y = 0;
  // Coordinates in metres. Rotate about the translated world origin.
  double value(double px, double py, uint32_t seed, double cs, double sn) const {
    double u = ((px-x)*cs + (py-y)*sn)/size;
    double v = ((py-y)*cs - (px-x)*sn)/size;
    if (!(std::abs(u)<1e14 && std::abs(v)<1e14)) return 0;
    auto a = int64_t(std::floor(u)), b = int64_t(std::floor(v));
    auto hash = [&](int i,int j) {
      return ((uint64_t(uint32_t(a+i))<<32)|uint32_t(b+j)) ^
             (uint64_t(seed)*0x9e3779b97f4a7c15ULL);
    };
    auto sat=[](double z){return std::clamp(z,0.,1.);};
    if(kind==2) {
      auto fade=[](double t){return t*t*t*(t*(t*6-15)+10);};
      auto dot=[&](int i,int j){
        double r=6.28318530718*random01(hash(i,j));
        return std::cos(r)*(u-a-i)+std::sin(r)*(v-b-j);
      };
      return sat(.5+2.8*std::lerp(std::lerp(dot(0,0),dot(1,0),fade(u-a)),
                                  std::lerp(dot(0,1),dot(1,1),fade(u-a)),fade(v-b)));
    }
    if(kind==3 || kind==5) {
      double first=100, second=100;
      for(int i=-2;i<=2;i++) for(int j=-2;j<=2;j++){
        double dx=u-a-i-random01(hash(i,j)), dy=v-b-j-random01(hash(i,j)^0xafcd321ULL);
        double d=dx*dx+dy*dy;
        if(d<first){second=first;first=d;}else second=std::min(second,d);
      }
      return kind==3 ? sat(1.3-6*(std::sqrt(second)-std::sqrt(first)))
                     : sat(1.25-7*first);
    }
    double f=patchNoise(u,v,seed);
    if(kind==4) return sat(9*(.7*f+.2*patchNoise(2*u,2*v,seed+1)
                               +.1*patchNoise(5*u,5*v,seed+2)-.49));
    return sat(3*f-1);
  }
  void apply(Result &out, const Config &c) const {
    if(!kind || !(size>0)) return;
    double cs=std::cos(angle),sn=std::sin(angle);
    size_t n=0;
    for(size_t i=0;i<out.items.size();++i){
      auto p=out.items[i];
      if(random01((uint64_t(c.seed)<<32)+8*i+0x21ab881ULL) <
         value(p.x*c.metersPerUnit,p.y*c.metersPerUnit,c.seed,cs,sn))
        out.items[n++]=p;
    }
    out.items.resize(n);
  }
};
}
