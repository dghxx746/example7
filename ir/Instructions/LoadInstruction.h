///
/// @file LoadInstruction.h
/// @brief 加载指令：从地址加载值
///
#pragma once

#include <string>
#include "Instruction.h"

class Function;

///
/// @brief 加载指令: result = *addr
///
class LoadInstruction : public Instruction {

public:
	///
	/// @brief 构造函数
	/// @param _func 所属函数
	/// @param addr 地址Value
	/// @param _type 加载值的类型
	///
	LoadInstruction(Function * _func, Value * addr, Type * _type)
		: Instruction(_func, IRInstOperator::IRINST_OP_LOAD, _type)
	{
		addOperand(addr);
	}

	/// @brief 转换成字符串
	void toString(std::string & str) override;

	Value * getAddr() { return getOperand(0); }
};
