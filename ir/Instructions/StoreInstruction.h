///
/// @file StoreInstruction.h
/// @brief 存储指令：将值存储到地址
///
#pragma once

#include <string>
#include "Instruction.h"
#include "VoidType.h"

class Function;

///
/// @brief 存储指令: *addr = val
///
class StoreInstruction : public Instruction {

public:
	///
	/// @brief 构造函数
	/// @param _func 所属函数
	/// @param addr 目标地址Value
	/// @param val 要存储的值
	///
	StoreInstruction(Function * _func, Value * addr, Value * val)
		: Instruction(_func, IRInstOperator::IRINST_OP_STORE, VoidType::getType())
	{
		addOperand(addr);
		addOperand(val);
	}

	/// @brief 转换成字符串
	void toString(std::string & str) override;

	Value * getAddr() { return getOperand(0); }
	Value * getStoreVal() { return getOperand(1); }
};
