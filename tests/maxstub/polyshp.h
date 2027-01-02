#pragma once
#include "max.h"
constexpr SClass_ID SHAPE_CLASS_ID=0x40;struct PolyPt{Point3 p;};struct PolyLine{std::vector<PolyPt>pts;int numPts=0;bool closed=false;BOOL IsClosed(){return closed;}};struct PolyShape{std::vector<PolyLine>lines;int numLines=0;};
