// NOT the 3ds Max SDK. A tiny stand-in with just what plugin.cpp uses, so its
// logic can be tested without Max. Real builds use Autodesk's headers.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <map>
#include <string>
#include <vector>
#define WINAPI
#define __declspec(x)
#define TRUE 1
#define FALSE 0
using BOOL=int; using DWORD=unsigned; using ULONG=unsigned long; using HINSTANCE=void*; using HWND=void*; using LPVOID=void*;
using MCHAR=wchar_t; using TimeValue=int; using ParamID=short; using MapID=short; using MtlID=unsigned short; using SClass_ID=unsigned long; using PartID=unsigned long;
constexpr int DLL_PROCESS_ATTACH=1; constexpr ULONG VERSION_3DSMAX=0;
struct MSTR{std::wstring s; MSTR(const wchar_t*c=L""):s(c){} bool operator==(const wchar_t*c)const{return s==c;} bool operator!=(const wchar_t*c)const{return s!=c;} };
struct Class_ID{unsigned long a=0,b=0; Class_ID(unsigned long x=0,unsigned long y=0):a(x),b(y){} bool operator==(const Class_ID&)const=default;};
inline const Class_ID triObjectClassID(9,0);
struct Interval{int a,b; Interval(int x=1,int y=0):a(x),b(y){} void SetInstant(int t){a=b=t;} void SetEmpty(){a=1;b=0;} bool InInterval(int t)const{return a<=t&&t<=b;} Interval&operator&=(const Interval&o){a=std::max(a,o.a);b=std::min(b,o.b);return*this;}};
inline const Interval FOREVER(-1000000000,1000000000),NEVER(1,0);
struct Matrix3;
struct Point3{float x=0,y=0,z=0;Point3()=default;Point3(float a,float b,float c):x(a),y(b),z(c){} Point3 operator-(Point3 o)const{return{x-o.x,y-o.y,z-o.z};}Point3 operator+(Point3 o)const{return{x+o.x,y+o.y,z+o.z};}Point3 operator*(float s)const{return{x*s,y*s,z*s};}Point3 operator*(const Matrix3&)const;};
using UVVert=Point3; inline float Length(Point3 p){return std::sqrt(p.x*p.x+p.y*p.y+p.z*p.z);}
struct Matrix3{Point3 r[4];Matrix3(BOOL=1){IdentityMatrix();}Matrix3(Point3 a,Point3 b,Point3 c,Point3 d):r{a,b,c,d}{}
 void IdentityMatrix(){r[0]={1,0,0};r[1]={0,1,0};r[2]={0,0,1};r[3]={0,0,0};}Point3 GetTrans()const{return r[3];}Point3 GetRow(int i)const{return r[i];}void SetTrans(Point3 p){r[3]=p;}
 float det()const{return r[0].x*(r[1].y*r[2].z-r[1].z*r[2].y)-r[0].y*(r[1].x*r[2].z-r[1].z*r[2].x)+r[0].z*(r[1].x*r[2].y-r[1].y*r[2].x);}BOOL Parity()const{return det()<0;}
 Matrix3 operator*(const Matrix3&m)const{Matrix3 o;Matrix3 l=m;l.r[3]={0,0,0};for(int i=0;i<3;i++)o.r[i]=r[i]*l;o.r[3]=r[3]*m;return o;}};
inline Point3 Point3::operator*(const Matrix3&m)const{return m.r[0]*x+m.r[1]*y+m.r[2]*z+m.r[3];}
inline Matrix3 Inverse(const Matrix3&m){float d=1/m.det();auto&a=m.r;Matrix3 o;o.r[0]={d*(a[1].y*a[2].z-a[1].z*a[2].y),d*(a[0].z*a[2].y-a[0].y*a[2].z),d*(a[0].y*a[1].z-a[0].z*a[1].y)};o.r[1]={d*(a[1].z*a[2].x-a[1].x*a[2].z),d*(a[0].x*a[2].z-a[0].z*a[2].x),d*(a[0].z*a[1].x-a[0].x*a[1].z)};o.r[2]={d*(a[1].x*a[2].y-a[1].y*a[2].x),d*(a[0].y*a[2].x-a[0].x*a[2].y),d*(a[0].x*a[1].y-a[0].y*a[1].x)};o.r[3]={0,0,0};o.r[3]=(a[3]*-1)*o;return o;}
struct Box3{Point3 pmin{1e30f,1e30f,1e30f},pmax{-1e30f,-1e30f,-1e30f};Box3()=default;Box3(Point3 a,Point3 b):pmin(a),pmax(b){}void Init(){*this=Box3();}BOOL IsEmpty()const{return pmin.x>pmax.x;}Point3 operator[](int i)const{return{i&1?pmax.x:pmin.x,i&2?pmax.y:pmin.y,i&4?pmax.z:pmin.z};}
 Box3&operator+=(Point3 p){pmin={std::min(pmin.x,p.x),std::min(pmin.y,p.y),std::min(pmin.z,p.z)};pmax={std::max(pmax.x,p.x),std::max(pmax.y,p.y),std::max(pmax.z,p.z)};return*this;}Box3&operator+=(const Box3&b){if(!b.IsEmpty()){*this+=b.pmin;*this+=b.pmax;}return*this;}Box3 operator*(const Matrix3&m)const{Box3 o;if(!IsEmpty())for(int i=0;i<8;i++)o+=(*this)[i]*m;return o;}};
struct Face{DWORD v[3]{};MtlID id=0;void setVerts(int a,int b,int c){v[0]=a;v[1]=b;v[2]=c;}void setEdgeVisFlags(int,int,int){}void setSmGroup(DWORD){}void setMatID(MtlID i){id=i;}MtlID getMatID()const{return id;}};
struct TVFace{DWORD t[3]{};void setTVerts(int a,int b,int c){t[0]=a;t[1]=b;t[2]=c;}};
struct Mesh{struct Map{std::vector<UVVert>v;std::vector<TVFace>f;};std::vector<Point3>vs;std::vector<Face>faces;std::map<int,Map>maps;
 int getNumVerts()const{return int(vs.size());}int getNumFaces()const{return int(faces.size());}void setNumVerts(int n){vs.resize(n);}void setNumFaces(int n){faces.resize(n);}void setVert(int i,Point3 p){vs.at(i)=p;}Point3&getVert(int i){return vs.at(i);}void FreeAll(){*this=Mesh();}void InvalidateGeomCache(){}void InvalidateTopologyCache(){}Box3 getBoundingBox(){Box3 b;for(auto p:vs)b+=p;return b;}
 int getNumMaps()const{return maps.empty()?0:maps.rbegin()->first+1;}BOOL mapSupport(int c)const{return maps.count(c)>0;}void setMapSupport(int c,BOOL){maps[c];}void setNumMapVerts(int c,int n){maps[c].v.resize(n);}void setNumMapFaces(int c,int n){maps[c].f.resize(n);}int getNumMapVerts(int c)const{return int(maps.at(c).v.size());}UVVert*mapVerts(int c){return maps.at(c).v.data();}TVFace*mapFaces(int c){return maps.at(c).f.data();}};
struct Color{Color(DWORD){}Color(float,float,float){}};
enum RefMessage{REFMSG_CHANGE=1};enum RefResult{REF_SUCCEED,REF_FAIL};constexpr PartID PART_ALL=~0ul,PART_GEOM=1,PART_TOPO=2;constexpr DWORD REDRAW_INTERACTIVE=2;
struct INode;struct IParamBlock2;struct ReferenceMaker;struct IObjParam;struct IPoint2{int x=0,y=0;};struct Rect{Rect()=default;Rect(IPoint2,IPoint2){}};struct Ray{Point3 p,dir;};
constexpr DWORD GW_Z_BUFFER=1;constexpr int LINE_COLOR=0;struct GraphicsWindow{int lines=0;DWORD getRndLimits(){return 1;}void setRndLimits(DWORD){}void setTransform(const Matrix3&){}void setColor(int,float,float,float){}void polyline(int n,Point3*,Point3*,BOOL,int*){lines=n;}int getWinSizeX(){return 1;}int getWinSizeY(){return 1;}};
struct ViewExp{INode*hit=nullptr;GraphicsWindow gw;INode*GetClosestHit(){return hit;}GraphicsWindow*getGW(){return&gw;}bool IsAlive(){return true;}void MapScreenToWorldRay(float x,float y,Ray&r){r.p={x,y,50000};r.dir={0,0,-1};}};
enum{MODIFY_COMMAND=1,CID_USER=1000};constexpr int MOUSE_CTRL=2;struct ChangeForegroundCallback;struct MouseCallBack{virtual int proc(HWND,int,int,int,IPoint2)=0;};
struct CommandMode{virtual int Class()=0;virtual int ID()=0;virtual MouseCallBack*MouseProc(int*)=0;virtual ChangeForegroundCallback*ChangeFGProc()=0;virtual BOOL ChangeFG(CommandMode*)=0;virtual void EnterMode()=0;virtual void ExitMode()=0;};
struct ViewportDisplayCallback{virtual void Display(TimeValue,ViewExp*,int)=0;virtual void GetViewportRect(TimeValue,ViewExp*,Rect*)=0;virtual BOOL Foreground()=0;};
inline int GetTicksPerFrame(){return 160;}
struct Animatable{virtual~Animatable()=default;virtual Class_ID ClassID(){return{};}virtual SClass_ID SuperClassID(){return 0x10;}virtual void GetClassName(MSTR&,bool)const{}virtual void DeleteThis(){}virtual void BeginEditParams(IObjParam*,ULONG,Animatable*){}virtual void EndEditParams(IObjParam*,ULONG,Animatable*){}};
struct RefMaker;struct ReferenceMaker:Animatable{void ReplaceReference(int,ReferenceMaker*){}virtual RefResult NotifyRefChanged(const Interval&,ReferenceMaker*,PartID&,RefMessage,BOOL){return REF_SUCCEED;}RefResult TestForLoop(const Interval&,ReferenceMaker*){return REF_SUCCEED;}void NotifyDependents(const Interval&,PartID,RefMessage){}};
using ReferenceTarget=ReferenceMaker;using RefTargetHandle=ReferenceTarget*;struct RemapDir{RefTargetHandle CloneRef(RefTargetHandle r){return r;}};
struct CreateMouseCallBack{virtual~CreateMouseCallBack()=default;virtual int proc(ViewExp*,int,int,int,IPoint2,Matrix3&)=0;};enum{MOUSE_ABORT,MOUSE_POINT,MOUSE_MOVE,MOUSE_FREEMOVE,MOUSE_PROPCLICK,CREATE_ABORT,CREATE_STOP,CREATE_CONTINUE};
struct View{};struct Object:ReferenceTarget{virtual BOOL CanConvertToType(Class_ID){return FALSE;}virtual Object*ConvertToType(TimeValue,Class_ID){return nullptr;}virtual Interval ObjectValidity(TimeValue){return FOREVER;}};struct ObjectState{Object*obj;};
struct Mtl:ReferenceTarget{std::wstring name;std::vector<Mtl*>subs;bool multi=false;BOOL IsMultiMtl(){return multi;}int NumSubMtls(){return int(subs.size());}Mtl*GetSubMtl(int i){return subs[i];}void SetSubMtl(int i,Mtl*m){subs[i]=m;}MSTR GetName(){return name.c_str();}void SetName(const MSTR&n){name=n.s;}};
struct INode:ReferenceTarget{std::vector<INode*>kids;int NumberOfChildren(){return int(kids.size());}INode*GetChildNode(int i){return kids[i];}ULONG GetHandle(){return ULONG(reinterpret_cast<size_t>(this)>>4);}Object*GetObjectRef(){return obj;}Object*obj=nullptr;Mtl*mtl=nullptr;Matrix3 tm,offset;std::wstring name;ObjectState EvalWorldState(TimeValue){return{obj};}Matrix3 GetNodeTM(TimeValue,Interval* =nullptr){return tm;}Matrix3 GetObjectTM(TimeValue,Interval* =nullptr){return offset*tm;}Matrix3 GetObjTMAfterWSM(TimeValue,Interval* =nullptr){return offset*tm;}Mtl*GetMtl(){return mtl;}void SetMtl(Mtl*m){mtl=m;}const MCHAR*GetName(){return name.c_str();}DWORD GetWireColor(){return 0;}};
struct PickNodeCallback{virtual BOOL Filter(INode*)=0;};struct PickModeCallback{virtual BOOL HitTest(IObjParam*,HWND,ViewExp*,IPoint2,int){return 0;}virtual BOOL Pick(IObjParam*,ViewExp*){return 0;}virtual BOOL RightClick(IObjParam*,ViewExp*){return 0;}virtual void ExitMode(IObjParam*){}virtual PickNodeCallback*GetFilter(){return nullptr;}};
struct INodeTab{std::vector<INode*>n;int Count(){return int(n.size());}INode*operator[](int i){return n[i];}};
struct HitByNameDlgCallback{virtual const MCHAR*dialogTitle()=0;virtual const MCHAR*buttonText()=0;virtual BOOL singleSelect()=0;virtual BOOL useFilter()=0;virtual int filter(INode*)=0;virtual BOOL useProc()=0;virtual void proc(INodeTab&)=0;};
enum{SYSLOG_ERROR,DISPLAY_DIALOG};struct LogSys{void LogEntry(DWORD,BOOL,const MCHAR*,const MCHAR*,...){}};
struct IObjParam{INode*own=nullptr;int redraws=0;PickModeCallback*mode=nullptr;INodeTab list;LogSys log;TimeValue time=0;TimeValue GetTime(){return time;}CommandMode*command=nullptr;int shown=0;ViewExp view;void RegisterViewportDisplayCallback(BOOL,ViewportDisplayCallback*){shown++;}void UnRegisterViewportDisplayCallback(BOOL,ViewportDisplayCallback*){shown--;}void SetCommandMode(CommandMode*m){auto*o=command;command=m;if(o)o->ExitMode();m->EnterMode();}void DeleteMode(CommandMode*m){if(command==m){command=nullptr;m->ExitMode();}}ViewExp&GetViewExp(HWND){return view;}void RedrawViews(int,DWORD=0){redraws++;}INode*PickNode(HWND,IPoint2,PickNodeCallback*){return nullptr;}void SetPickMode(PickModeCallback*m){mode=m;}void ClearPickMode(){auto*m=mode;mode=nullptr;if(m)m->ExitMode(this);}void DoHitByNameDialog(HitByNameDlgCallback*c){c->proc(list);}LogSys*Log(){return&log;}INode*FindNodeFromBaseObject(ReferenceTarget*){return own;}};
inline IObjParam core;inline IObjParam*GetCOREInterface(){return&core;}inline IObjParam*GetCOREInterface7(){return&core;}
struct Hold{int depth=0,accepted=0;void Begin(){depth++;}void Accept(const MCHAR*){depth--;accepted++;}};inline Hold theHold;
inline int accel=0;inline void DisableAccelerators(){accel++;}inline void EnableAccelerators(){accel--;}
inline const SClass_ID GEOMOBJECT_CLASS_ID=0x10;
struct ClassDesc{virtual~ClassDesc()=default;};
