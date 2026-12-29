#pragma once
#include "forest.hpp"
namespace flf {
constexpr int rowLimit=32, meshLimit=10+4*rowLimit;
inline unsigned sourceSlot(unsigned m,bool mixed){
  if(m>=10) return (m-10)/4;
  return mixed ? (m<8 ? m/4 : m-6) : m+2;
}
struct Row {
  int kind=0; // 1..11 plant, 12 mesh, negative muted
  float weight=1, low=.8f, high=1.2f, height=0, patch=0;
  void assign(Config &c,int row) const {
    if(kind<=0 || weight<=0) return;
    int base=10+row*4;
    c.weights.at(base)=kind==12 ? weight : weight*.5;
    c.weights.at(base+1)=kind==12 ? 0 : weight*.5;
  }
  float scale(double t) const {
    return float(std::lerp(std::min(low,high),std::max(low,high),t));
  }
};
}
