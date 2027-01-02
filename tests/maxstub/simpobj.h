#pragma once
#include "iparamb2.h"
struct SimpleObject2:Object{IParamBlock2*pblock2=nullptr;Interval ivalid;Mesh mesh;int builds=0;virtual void BuildMesh(TimeValue)=0;void UpdateMesh(TimeValue t){if(!ivalid.InInterval(t)){builds++;BuildMesh(t);}}
 virtual const MCHAR*GetObjectName(bool)const{return L"";}virtual CreateMouseCallBack*GetCreateMouseCallBack(){return nullptr;}virtual BOOL HasUVW(){return 0;}virtual RefTargetHandle Clone(RemapDir&){return nullptr;}void BaseClone(ReferenceTarget*,ReferenceTarget*,RemapDir&){}
 RefResult NotifyRefChanged(const Interval&,RefTargetHandle,PartID&,RefMessage,BOOL)override{ivalid.SetEmpty();return REF_SUCCEED;}
 virtual void GetLocalBoundBox(TimeValue,INode*,ViewExp*,Box3&){}virtual void GetWorldBoundBox(TimeValue,INode*,ViewExp*,Box3&){}virtual void GetDeformBBox(TimeValue,Box3&,Matrix3*,BOOL){}
 virtual int RenderBegin(TimeValue,ULONG){return 0;}virtual int NumberOfRenderMeshes(){return 0;}virtual Mesh*GetMultipleRenderMesh(TimeValue,INode*,View&,BOOL&,int){return nullptr;}virtual void GetMultipleRenderMeshTM(TimeValue,INode*,View&,int,Matrix3&,Interval&){}virtual Mesh*GetRenderMesh(TimeValue,INode*,View&,BOOL&){return nullptr;}};
inline void ClassDesc2::MakeAutoParamBlocks(ReferenceMaker*o){auto*s=static_cast<SimpleObject2*>(o);auto*b=s->pblock2=new IParamBlock2;b->owner=o;b->nt[20];b->ft[21];b->v={{3,.05},{4,42},{5,.8},{6,1.2},{9,100},{22,2.5},{23,45},{24,360},{25,3},{26,0},{27,1}};}
