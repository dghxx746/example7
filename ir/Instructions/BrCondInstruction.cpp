///
/// @file BrCondInstruction.cpp
/// @brief 条件分支指令实现
///
#include "BrCondInstruction.h"
#include "LabelInstruction.h"
#include "VoidType.h"

BrCondInstruction::BrCondInstruction(Function * _func, Value * _cond,
				     LabelInstruction * _trueLabel, LabelInstruction * _falseLabel)
	: Instruction(_func, IRInstOperator::IRINST_OP_BR_COND, VoidType::getType()),
	  trueLabel(_trueLabel), falseLabel(_falseLabel)
{
	addOperand(_cond);
}

LabelInstruction * BrCondInstruction::getTrueLabel() const
{
	return trueLabel;
}

LabelInstruction * BrCondInstruction::getFalseLabel() const
{
	return falseLabel;
}

Value * BrCondInstruction::getCond() const
{
	return const_cast<BrCondInstruction *>(this)->getOperand(0);
}

void BrCondInstruction::toString(std::string & str)
{
	str = "bc " + getOperand(0)->getIRName() +
		", label " + trueLabel->getIRName() +
		", label " + falseLabel->getIRName();
}
