#pragma once
#include "../iparamb2.h"
#include <QtWidgets>
namespace MaxSDK{class QMaxParamBlockWidget:public QWidget{public:using QWidget::QWidget;virtual void SetParamBlock(ReferenceMaker*,IParamBlock2*const)=0;virtual void UpdateUI(const TimeValue){}virtual void UpdateParameterUI(const TimeValue,const ParamID,const int){}};}
