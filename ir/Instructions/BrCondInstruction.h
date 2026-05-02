///
/// @file BrCondInstruction.h
/// @brief 条件分支指令头文件
///
#pragma once

#include "Instruction.h"

class LabelInstruction;

///
/// @brief 条件分支指令，根据条件值跳转到真标签或假标签
/// 操作数0: 条件值(非零为真)
/// 操作数1: 真标签(LabelInstruction*)
/// 操作数2: 假标签(LabelInstruction*)
///
class BrCondInstruction : public Instruction {

public:
	/// @brief 构造函数
	/// @param _func 所在函数
	/// @param _cond 条件值
	/// @param _trueLabel 为真时的目标标签
	/// @param _falseLabel 为假时的目标标签
	BrCondInstruction(Function * _func, Value * _cond,
			  LabelInstruction * _trueLabel, LabelInstruction * _falseLabel);

	/// @brief 获取真目标标签
	LabelInstruction * getTrueLabel() const;

	/// @brief 获取假目标标签
	LabelInstruction * getFalseLabel() const;

	/// @brief 获取条件值
	Value * getCond() const;

	/// @brief 转换成IR指令文本形式
	/// @param str IR指令文本
	void toString(std::string & str) override;

private:
	/// @brief 真目标标签
	LabelInstruction * trueLabel;

	/// @brief 假目标标签
	LabelInstruction * falseLabel;
};
