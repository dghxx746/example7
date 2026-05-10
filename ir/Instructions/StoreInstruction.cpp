///
/// @file StoreInstruction.cpp
/// @brief 存储指令实现
///

#include "StoreInstruction.h"

void StoreInstruction::toString(std::string & str)
{
	str = "*" + getOperand(0)->getIRName() + " = " + getOperand(1)->getIRName();
}
