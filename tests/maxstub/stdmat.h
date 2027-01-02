#pragma once
#include "max.h"
struct StdMat:Mtl{void SetDiffuse(Color,TimeValue){}void SetTwoSided(BOOL){}};struct MultiMtl:Mtl{MultiMtl(){multi=true;}void SetNumSubMtls(int n){subs.resize(n);}};inline StdMat*NewDefaultStdMat(){return new StdMat;}inline MultiMtl*NewDefaultMultiMtl(){return new MultiMtl;}
