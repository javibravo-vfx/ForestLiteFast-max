// Fixed PB tabs keep native node references and row identity through undo and cloning.
flf::Row readRow(IParamBlock2 *b, TimeValue t, int i) {
  return {b->GetInt(rowKind,t,i),b->GetFloat(rowWeight,t,i),
          b->GetFloat(rowMin,t,i),b->GetFloat(rowMax,t,i),
          b->GetFloat(rowHeight,t,i),b->GetFloat(rowPatch,t,i)};
}
void writeRow(IParamBlock2 *b, TimeValue t, int i, flf::Row r, INode *node) {
  b->SetValue(rowNode,t,node,i);
  b->SetValue(rowWeight,t,r.weight,i);
  b->SetValue(rowMin,t,r.low,i);
  b->SetValue(rowMax,t,r.high,i);
  b->SetValue(rowHeight,t,r.height,i);
  b->SetValue(rowPatch,t,r.patch,i);
  b->SetValue(rowKind,t,r.kind,i);
}
class GeometryUI final : public ParamMap2UserDlgProc {
  static constexpr const wchar_t *names[]={L"",L"Golf",L"Lawn",L"Park",L"Wild",
      L"Meadow",L"Dry",L"Roadside",L"Wetland",L"Pine",L"Oak",L"Birch",L"Model"};
  int selected(HWND h){
    int k=int(SendDlgItemMessage(h,950,LB_GETCURSEL,0,0));
    return k<0 ? -1 : int(SendDlgItemMessage(h,950,LB_GETITEMDATA,k,0));
  }
  void sync(HWND h,IParamBlock2 *b,TimeValue t,int pick){
    HWND list=GetDlgItem(h,950);
    if(!list || !b) return;
    int top=int(SendMessage(list,LB_GETTOPINDEX,0,0));
    SendMessage(list,WM_SETREDRAW,FALSE,0);
    SendMessage(list,LB_RESETCONTENT,0,0);
    int sel=0;
    for(int i=0;i<flf::rowLimit;i++){
      auto r=readRow(b,t,i);
      if(!r.kind) continue;
      auto node=b->GetINode(rowNode,t,i);
      const wchar_t *name=std::abs(r.kind)==12 ? (node? node->GetName():L"Missing") : names[std::abs(r.kind)];
      wchar_t line[96]{};
      std::swprintf(line,96,L"%ls%.3g   %.48ls",r.kind<0?L"Off  ":L"",r.weight,name);
      int k=int(SendMessageW(list,LB_ADDSTRING,0,reinterpret_cast<LPARAM>(line)));
      SendMessage(list,LB_SETITEMDATA,k,i);
      if(i==pick) sel=k;
    }
    SendMessage(list,LB_SETTOPINDEX,top,0);
    SendMessage(list,LB_SETCURSEL,sel,0);
    SendMessage(list,WM_SETREDRAW,TRUE,0);
    InvalidateRect(list,nullptr,TRUE);
    int i=selected(h);
    for(int id=955;id<=963;id++) EnableWindow(GetDlgItem(h,id),i>=0);
    auto r=i<0 ? flf::Row{} : readRow(b,t,i);
    SetDlgItemTextW(h,955,r.kind<0?L"Enable":L"Mute");
    float vals[]={r.weight,r.low,r.high,r.height,r.patch};
    for(int j=0;j<5;j++){
      if(auto e=GetICustEdit(GetDlgItem(h,959+j))){
        e->SetText(vals[j],4);
        ReleaseICustEdit(e);
      }
    }
    EnableWindow(GetDlgItem(h,962),i>=0 && std::abs(r.kind)!=12);
  }
public:
  void DeleteThis() override {}
  void Update(TimeValue t,Interval &,IParamMap2 *map) override {
    if(!map) return;
    auto h=map->GetHWnd();
    if(h && GetDlgItem(h,950)) sync(h,map->GetParamBlock(),t,selected(h));
  }
  INT_PTR DlgProc(TimeValue t,IParamMap2 *map,HWND h,UINT msg,WPARAM wp,LPARAM lp) override {
    if(!map) return FALSE;
    auto b=map->GetParamBlock();
    if(msg==WM_MEASUREITEM && wp==950 && lp){
      RECT rect{0,0,10,12};
      MapDialogRect(h,&rect);
      reinterpret_cast<MEASUREITEMSTRUCT*>(lp)->itemHeight=rect.bottom;
      return TRUE;
    }
    if(msg==WM_DRAWITEM && wp==950 && lp && b){
      auto &d=*reinterpret_cast<DRAWITEMSTRUCT*>(lp);
      RECT box=d.rcItem;
      auto dc=d.hDC;
      int saved=SaveDC(dc);
      auto brush=static_cast<HBRUSH>(GetStockObject(DC_BRUSH));
      SelectObject(dc,brush);
      SelectObject(dc,GetStockObject(NULL_PEN));
      SetDCBrushColor(dc,(d.itemState&ODS_SELECTED)?RGB(26,79,97):RGB(38,43,48));
      FillRect(dc,&box,brush);
      if(d.itemID!=UINT(-1) && d.itemData<flf::rowLimit){
        int kind=b->GetInt(rowKind,t,int(d.itemData));
        int r=std::max(3,int(box.bottom-box.top)/3),x=box.left+r+3,y=(box.top+box.bottom)/2;
        COLORREF palette[]={RGB(85,220,239),RGB(255,202,74),RGB(136,224,136),RGB(241,142,206)};
        SetDCBrushColor(dc,kind<0?RGB(129,129,129):palette[d.itemData%4]);
        int k=std::abs(kind);
        if(k==12) Rectangle(dc,x-r,y-r,x+r,y+r);
        else if(k>=9){
          Rectangle(dc,x-1,y,x+2,y+r+1);
          if(k==9){
            POINT pts[]={{x-r,y+r-2},{x,y-r},{x+r,y+r-2}};
            Polygon(dc,pts,3);
          } else Ellipse(dc,x-r,y-r,x+r,y+r-2);
        } else {
          POINT pts[]={{x-r,y-r+2},{x-1,y},{x,y-r},{x+1,y},{x+r,y-r+2},{x+1,y+r},{x-1,y+r}};
          Polygon(dc,pts,7);
        }
        wchar_t label[96]{};
        SendMessageW(d.hwndItem,LB_GETTEXT,d.itemID,reinterpret_cast<LPARAM>(label));
        box.left=x+r+4;
        SetBkMode(dc,TRANSPARENT);
        SetTextColor(dc,kind<0?RGB(160,160,160):RGB(239,244,248));
        DrawTextW(dc,label,-1,&box,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
      }
      RestoreDC(dc,saved);
      return TRUE;
    }
    if(msg==WM_INITDIALOG){
      for(int k=1;k<=11;k++)
        SendDlgItemMessageW(h,951,CB_ADDSTRING,0,reinterpret_cast<LPARAM>(names[k]));
      SendDlgItemMessage(h,951,CB_SETCURSEL,1,0);
      sync(h,b,t,0);
      return FALSE;
    }
    if(msg!=WM_COMMAND || !b) return FALSE;
    int id=LOWORD(wp), i=selected(h);
    if(id==950 && HIWORD(wp)==LBN_SELCHANGE){sync(h,b,t,i);return TRUE;}
    if(id<952 || id>958 || id==953 || HIWORD(wp)!=BN_CLICKED) return FALSE;
    if(id>=955 && i<0) return TRUE;
    auto r=i>=0 ? readRow(b,t,i) : flf::Row{};
    auto node=i>=0 ? b->GetINode(rowNode,t,i) : nullptr;
    if(id==952 || id==954 || id==956){
      if(id!=956){
        r={};
        r.kind=id==952 ? 1+int(SendDlgItemMessage(h,951,CB_GETCURSEL,0,0)) : 12;
        node=id==954 ? b->GetINode(pendingNode,t) : nullptr;
        if(id==954 && !node){MessageBoxW(h,L"Pick a model first.",title,MB_OK);return TRUE;}
      }
      for(i=0;i<flf::rowLimit && b->GetInt(rowKind,t,i);++i){}
      if(i==flf::rowLimit){MessageBoxW(h,L"32 sources maximum.",title,MB_OK);return TRUE;}
    } else if(id==955) r.kind=-r.kind;
    else if(id==957){r={};node=nullptr;}
    else {
      float *vals[]={&r.weight,&r.low,&r.high,&r.height,&r.patch};
      for(int j=0;j<5;j++){
        auto e=GetICustEdit(GetDlgItem(h,959+j));
        if(!e) return TRUE;
        BOOL ok=FALSE;
        float v=e->GetFloat(&ok);
        ReleaseICustEdit(e);
        if(!ok || !std::isfinite(v) || v<0 || v>10000 || ((j==1||j==2) && v<=0)){
          MessageBoxW(h,L"Use positive scales and non-negative values up to 10000.",title,MB_OK);
          return TRUE;
        }
        *vals[j]=v;
      }
    }
    bool own=!theHold.Holding();
    if(own) theHold.Begin();
    writeRow(b,t,i,r,node);
    if(id==952 || id==954 || id==956) b->SetValue(useList,t,TRUE);
    if(id==954) b->SetValue(pendingNode,t,static_cast<INode*>(nullptr));
    if(own) theHold.Accept(_T("Forest geometry"));
    sync(h,b,t,i);
    map->Invalidate();
    GetCOREInterface()->RedrawViews(t);
    return TRUE;
  }
} geometryUI;
