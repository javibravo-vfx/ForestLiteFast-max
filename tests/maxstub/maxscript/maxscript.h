#pragma once
#include "../max.h"
namespace MAXScript{enum class ScriptSource{NonEmbedded};}inline int scripts=0;inline BOOL ExecuteMAXScriptScript(const MCHAR*,MAXScript::ScriptSource,BOOL){scripts++;return 1;}
