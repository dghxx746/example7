///
/// @file CmpInstruction.h
/// @brief 比较指令头文件
///
#pragma once

#include "Instruction.h"

///
/// @brief 比较指令，对两个操作数进行比较，产生i32类型结果(1表示true, 0表示false)
///
class CmpInstruction : public Instruction {

public:
	/// @brief 构造函数
	/// @param _func 所在函数
	/// @param _op 比较操作码
	/// @param _srcVal1 左操作数
	/// @param _srcVal2 右操作数
	CmpInstruction(Function * _func, IRInstOperator _op, Value * _srcVal1, Value * _srcVal2);

	/// @brief 转换成IR指令文本形式
	/// @param str IR指令文本
	void toString(std::string & str) override;
};
