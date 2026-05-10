///
/// @file LoadInstruction.cpp
/// @brief 加载指令实现
///

#include "LoadInstruction.h"

void LoadInstruction::toString(std::string & str)
{
	str = getIRName() + " = *" + getOperand(0)->getIRName();
}
