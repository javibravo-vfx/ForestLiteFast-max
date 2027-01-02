#pragma once
#include "max.h"
struct IParticleObjectExt{std::vector<Point3>p;void UpdateParticles(INode*,TimeValue){}int NumParticles(){return int(p.size());}Point3*GetParticlePositionByIndex(int i){return&p[i];}int GetParticleBornIndex(int i){return i;}};inline IParticleObjectExt*flow=nullptr;inline IParticleObjectExt*GetParticleObjectExtInterface(Object*){return flow;}
