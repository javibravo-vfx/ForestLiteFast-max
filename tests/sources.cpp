#include "gallery.hpp"
#include "render_plan.hpp"
#include <iostream>
using namespace flf;
void check(bool v){if(!v) throw std::runtime_error("sources");}
int main(){
  std::vector<Triangle> field{{{0,0,0},{20,0,0},{0,20,0}}};
  Config c;
  c.weights.assign(meshLimit,0.);
  Row{9,3}.assign(c,0);
  Row{-3,8}.assign(c,1);
  Row{12,1}.assign(c,31);
  c.density=100;
  auto r=generate(field,c);
  int n=0;
  for(auto p:r.items){
    check(p.model==10 || p.model==11 || p.model==134);
    if(sourceSlot(p.model,true)==31) n++;
  }
  check(n>4700 && n<5300);
  check(Row{1,1,2,1}.scale(.25)==1.25);
  Layout l;
  l.mixed=true;
  l.patches[31]=2;
  auto f=r;
  filterLayout(f,c,l);
  check(f.items.size()<r.items.size() && f.items.size()>=r.items.size()-n);
  std::array<Size,meshLimit> costs{};
  costs[134]={25,25}; costs[10]={100,100}; costs[12]={5,5};
  auto plan=planMesh({{0,0,0,0,1,10},{0,0,0,0,1,134}},costs,true,30);
  check(plan.models==std::vector<uint32_t>({12,134}));
  Mask mask{2,1,{255,0}};
  auto left=r,right=r;
  maskXY(left,field,mask,42,false,0,1,0);
  maskXY(right,field,mask,42,false,0,1,0,.5,0);
  check(left.items.size()+right.items.size()==r.items.size() && left.items!=right.items);
  for(int i=6;i<12;i++){
    auto p=thumbnail(i);
    std::cout<<i<<" "<<p.count<<"\n";
    check(p.count>0 && p.dots==thumbnail(i).dots);
    if(i==6) continue;
    auto a=r,b=r,d=r;
    Field map{i-6,3};
    map.apply(a,c);map.apply(b,c);
    map.x=1;map.angle=.4;map.apply(d,c);
    check(a.items==b.items && a.items!=d.items && a.items.size()>1000 && a.items.size()<19000);
  }
  std::cout<<"PASS maps, list weights, patches, scale and render plan\n";
}
