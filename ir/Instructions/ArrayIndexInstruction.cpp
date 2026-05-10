///
/// @file ArrayIndexInstruction.cpp
/// @brief 数组下标地址计算指令实现
///

#include "ArrayIndexInstruction.h"

void ArrayIndexInstruction::toString(std::string & str)
{
	str = getIRName() + " = index " + getOperand(0)->getIRName() + ", " + getOperand(1)->getIRName();
}
