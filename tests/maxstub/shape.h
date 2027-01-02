#pragma once
#include "polyshp.h"
struct ShapeObject:Object{PolyShape s;SClass_ID SuperClassID()override{return SHAPE_CLASS_ID;}void MakePolyShape(TimeValue,PolyShape&o,int,BOOL){o=s;}};
