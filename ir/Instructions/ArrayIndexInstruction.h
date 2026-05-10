///
/// @file ArrayIndexInstruction.h
/// @brief 数组下标地址计算指令
///
#pragma once

#include <string>
#include "Instruction.h"

class Function;

///
/// @brief 数组下标地址计算指令: result = base + index * elemSize
///
class ArrayIndexInstruction : public Instruction {

public:
	///
	/// @brief 构造函数
	/// @param _func 所属函数
	/// @param base 数组基址Value
	/// @param index 下标Value
	/// @param elemSize 元素大小（字节）
	///
	ArrayIndexInstruction(Function * _func, Value * base, Value * index, int32_t elemSize)
		: Instruction(_func, IRInstOperator::IRINST_OP_ARRAY_INDEX, base->getType()),
		  elemSize(elemSize)
	{
		addOperand(base);
		addOperand(index);
	}

	/// @brief 转换成字符串
	void toString(std::string & str) override;

	Value * getBase() { return getOperand(0); }
	Value * getIndex() { return getOperand(1); }
	int32_t getElemSize() const { return elemSize; }

private:
	int32_t elemSize;
};
