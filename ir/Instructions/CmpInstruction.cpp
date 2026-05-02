///
/// @file CmpInstruction.cpp
/// @brief 比较指令实现
///
#include "CmpInstruction.h"
#include "IntegerType.h"

CmpInstruction::CmpInstruction(Function * _func, IRInstOperator _op, Value * _srcVal1, Value * _srcVal2)
	: Instruction(_func, _op, IntegerType::getTypeBool())
{
	addOperand(_srcVal1);
	addOperand(_srcVal2);
}

void CmpInstruction::toString(std::string & str)
{
	std::string opStr;
	switch (op) {
	case IRInstOperator::IRINST_OP_CMP_EQ:
		opStr = "eq";
		break;
	case IRInstOperator::IRINST_OP_CMP_NE:
		opStr = "ne";
		break;
	case IRInstOperator::IRINST_OP_CMP_LT:
		opStr = "lt";
		break;
	case IRInstOperator::IRINST_OP_CMP_GT:
		opStr = "gt";
		break;
	case IRInstOperator::IRINST_OP_CMP_LE:
		opStr = "le";
		break;
	case IRInstOperator::IRINST_OP_CMP_GE:
		opStr = "ge";
		break;
	default:
		opStr = "unknown_cmp";
		break;
	}

	str = getIRName() + " = icmp " + opStr + " " +
		getOperand(0)->getIRName() + ", " + getOperand(1)->getIRName();
}
