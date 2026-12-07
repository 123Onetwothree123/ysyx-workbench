module;
// 宏不能跨模块导出，改导出类型别名
#include "VysyxSoCFull.h"

export module TargetTop;

export using TargetTop = VysyxSoCFull;
