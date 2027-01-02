#pragma once
#include "max.h"
struct TriObject:Object{Mesh m;int reads=0;Mesh&GetMesh(){reads++;return m;}Class_ID ClassID()override{return triObjectClassID;}BOOL CanConvertToType(Class_ID)override{return 1;}Object*ConvertToType(TimeValue,Class_ID)override{return this;}};
