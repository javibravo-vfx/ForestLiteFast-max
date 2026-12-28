#include "plants.hpp"
#include "render_plan.hpp"
#include <iostream>
using namespace flf;
void require(bool value){if(!value)throw std::runtime_error("resize regression");}
int main(){
  std::array<Size,4> sizes{};
  for(unsigned i=0;i<4;i++){
    auto plant=grass(2,42+i%2,i>=2,0,0,1,-1);
    sizes[i]={plant.vertices.size(),plant.faces.size()};
  }
  Config c;c.weights={1,1};c.density=library[2].density;
  for(double side:{3.,5.,7.,8.,10.,20.,50.,2.,3.}){
    Vec a{},b{side,0,0},d{0,side,0},e=b+d;
    auto data=generate({{a,b,e},{a,e,d}},c);
    auto plan=planMesh(data.items,sizes,true);
    auto n=data.items.size();
    require(n==size_t(side*side*155));
    require(plan.faces>0 && plan.faces<=8000000 && plan.vertices<=8000000);
    require(plan.models.size()==std::min(n,size_t(8000000/sizes[2].cost())));
    for(size_t i=0;i<plan.models.size();i++){
      require(plan.models[i]%2==data.items[i].model);
      if(side<=10)require(plan.models[i]==data.items[i].model);
    }
    std::cout<<side<<"m: "<<n<<" requested, "<<plan.models.size()
             <<" returned, "<<plan.vertices<<" verts, "<<plan.faces<<" faces\n";
  }
  std::vector<Instance> mixed{{0,0,0,0,1,2},{0,0,0,0,1,1}};
  require(planMesh(mixed,sizes,true).models==std::vector<uint32_t>({2,1}));
  require(planMesh({},sizes,false).faces==0);
  require(planMesh(mixed,sizes,false,30).models.size()==1);
}
