///
/// @file IRGenerator.cpp
/// @brief AST遍历产生线性IR的源文件
/// @author zenglj (zenglj@live.com)
/// @version 1.2
/// @date 2024-11-29
///
/// @copyright Copyright (c) 2024
///
/// @par 修改日志:
/// <table>
/// <tr><th>Date       <th>Version <th>Author  <th>Description
/// <tr><td>2024-09-29 <td>1.0     <td>zenglj  <td>新建
/// <tr><td>2024-11-23 <td>1.1     <td>zenglj  <td>表达式版增强
/// <tr><td>2024-11-29 <td>1.2     <td>zenglj  <td>控制流与布尔表达式增强
/// </table>
///
#include <cstdint>
#include <cstdio>
#include <unordered_map>
#include <vector>
#include <iostream>

#include "AST.h"
#include "Common.h"
#include "Function.h"
#include "IRCode.h"
#include "IRGenerator.h"
#include "Module.h"
#include "EntryInstruction.h"
#include "LabelInstruction.h"
#include "ExitInstruction.h"
#include "FuncCallInstruction.h"
#include "BinaryInstruction.h"
#include "CmpInstruction.h"
#include "BrCondInstruction.h"
#include "MoveInstruction.h"
#include "GotoInstruction.h"

/// @brief 构造函数
/// @param _root AST的根
/// @param _module 符号表
IRGenerator::IRGenerator(ast_node * _root, Module * _module) : root(_root), module(_module)
{
	/* 算术 */
	ast2ir_handlers[ast_operator_type::AST_OP_MUL] = &IRGenerator::ir_mul;
	ast2ir_handlers[ast_operator_type::AST_OP_DIV] = &IRGenerator::ir_div;
	ast2ir_handlers[ast_operator_type::AST_OP_MOD] = &IRGenerator::ir_mod;
	ast2ir_handlers[ast_operator_type::AST_OP_NEG] = &IRGenerator::ir_neg;

	/* 叶子节点 */
	ast2ir_handlers[ast_operator_type::AST_OP_LEAF_LITERAL_UINT] = &IRGenerator::ir_leaf_node_uint;
	ast2ir_handlers[ast_operator_type::AST_OP_LEAF_VAR_ID] = &IRGenerator::ir_leaf_node_var_id;
	ast2ir_handlers[ast_operator_type::AST_OP_LEAF_TYPE] = &IRGenerator::ir_leaf_node_type;

	/* 表达式运算，加减 */
	ast2ir_handlers[ast_operator_type::AST_OP_SUB] = &IRGenerator::ir_sub;
	ast2ir_handlers[ast_operator_type::AST_OP_ADD] = &IRGenerator::ir_add;

	/* 语句 */
	ast2ir_handlers[ast_operator_type::AST_OP_ASSIGN] = &IRGenerator::ir_assign;
	ast2ir_handlers[ast_operator_type::AST_OP_RETURN] = &IRGenerator::ir_return;

	/* 函数调用 */
	ast2ir_handlers[ast_operator_type::AST_OP_FUNC_CALL] = &IRGenerator::ir_function_call;

	/* 函数定义 */
	ast2ir_handlers[ast_operator_type::AST_OP_FUNC_DEF] = &IRGenerator::ir_function_define;
	ast2ir_handlers[ast_operator_type::AST_OP_FUNC_FORMAL_PARAMS] = &IRGenerator::ir_function_formal_params;

	/* 变量定义语句 */
	ast2ir_handlers[ast_operator_type::AST_OP_DECL_STMT] = &IRGenerator::ir_declare_statment;
	ast2ir_handlers[ast_operator_type::AST_OP_VAR_DECL] = &IRGenerator::ir_variable_declare;

	/* 语句块 */
	ast2ir_handlers[ast_operator_type::AST_OP_BLOCK] = &IRGenerator::ir_block;

	/* 编译单元 */
	ast2ir_handlers[ast_operator_type::AST_OP_COMPILE_UNIT] = &IRGenerator::ir_compile_unit;

	/* 关系运算符 */
	ast2ir_handlers[ast_operator_type::AST_OP_EQ] = &IRGenerator::ir_eq;
	ast2ir_handlers[ast_operator_type::AST_OP_NE] = &IRGenerator::ir_ne;
	ast2ir_handlers[ast_operator_type::AST_OP_LT] = &IRGenerator::ir_lt;
	ast2ir_handlers[ast_operator_type::AST_OP_GT] = &IRGenerator::ir_gt;
	ast2ir_handlers[ast_operator_type::AST_OP_LE] = &IRGenerator::ir_le;
	ast2ir_handlers[ast_operator_type::AST_OP_GE] = &IRGenerator::ir_ge;

	/* 逻辑运算符 */
	ast2ir_handlers[ast_operator_type::AST_OP_LAND] = &IRGenerator::ir_land;
	ast2ir_handlers[ast_operator_type::AST_OP_LOR] = &IRGenerator::ir_lor;
	ast2ir_handlers[ast_operator_type::AST_OP_LNOT] = &IRGenerator::ir_lnot;

	/* 控制流 */
	ast2ir_handlers[ast_operator_type::AST_OP_IF] = &IRGenerator::ir_if;
	ast2ir_handlers[ast_operator_type::AST_OP_WHILE] = &IRGenerator::ir_while;
	ast2ir_handlers[ast_operator_type::AST_OP_BREAK] = &IRGenerator::ir_break;
	ast2ir_handlers[ast_operator_type::AST_OP_CONTINUE] = &IRGenerator::ir_continue;
}

/// @brief 遍历抽象语法树产生线性IR，保存到IRCode中
/// @param root 抽象语法树
/// @param IRCode 线性IR
/// @return true: 成功 false: 失败
bool IRGenerator::run()
{
	ast_node * node;

	// 从根节点进行遍历
	node = ir_visit_ast_node(root);

	return node != nullptr;
}

/// @brief 根据AST的节点运算符查找对应的翻译函数并执行翻译动作
/// @param node AST节点
/// @return 成功返回node节点，否则返回nullptr
ast_node * IRGenerator::ir_visit_ast_node(ast_node * node)
{
	// 空节点
	if (nullptr == node) {
		return nullptr;
	}

	bool result;

	std::unordered_map<ast_operator_type, ast2ir_handler_t>::const_iterator pIter;
	pIter = ast2ir_handlers.find(node->node_type);
	if (pIter == ast2ir_handlers.end()) {
		// 没有找到，则说明当前不支持
		result = (this->ir_default)(node);
	} else {
		result = (this->*(pIter->second))(node);
	}

	if (!result) {
		// 语义解析错误，则出错返回
		node = nullptr;
	}

	return node;
}

/// @brief 创建一个新的标签指令
LabelInstruction * IRGenerator::newLabel()
{
	return new LabelInstruction(module->getCurrentFunction());
}

/// @brief 未知节点类型的节点处理
bool IRGenerator::ir_default(ast_node * node)
{
	printf("Unknown node(%d)\n", (int) node->node_type);
	return true;
}

/// @brief 编译单元AST节点翻译成线性中间IR
bool IRGenerator::ir_compile_unit(ast_node * node)
{
	module->setCurrentFunction(nullptr);

	for (auto son: node->sons) {
		ast_node * son_node = ir_visit_ast_node(son);
		if (!son_node) {
			return false;
		}
	}

	return true;
}

/// @brief 函数定义AST节点翻译成线性中间IR
bool IRGenerator::ir_function_define(ast_node * node)
{
	bool result;

	if (module->getCurrentFunction()) {
		return false;
	}

	ast_node * type_node = node->sons[0];
	ast_node * name_node = node->sons[1];
	ast_node * param_node = node->sons[2];
	ast_node * block_node = node->sons[3];

	// Build formal params list from AST
	std::vector<FormalParam *> params;
	if (param_node) {
		for (auto & p : param_node->sons) {
			params.push_back(new FormalParam(p->type, p->name));
		}
	}

	Function * newFunc = module->newFunction(name_node->name, type_node->type, params);
	if (!newFunc) {
		return false;
	}

	module->setCurrentFunction(newFunc);
	module->enterScope();

	InterCode & irCode = newFunc->getInterCode();
	irCode.addInst(new EntryInstruction(newFunc));

	LabelInstruction * exitLabelInst = new LabelInstruction(newFunc);
	newFunc->setExitLabel(exitLabelInst);

	result = ir_function_formal_params(param_node);
	if (!result) {
		return false;
	}
	if (param_node) {
		node->blockInsts.addInst(param_node->blockInsts);
	}

	LocalVariable * retValue = nullptr;
	if (!type_node->type->isVoidType()) {
		retValue = static_cast<LocalVariable *>(module->newVarValue(type_node->type));
	}
	newFunc->setReturnValue(retValue);

	// Initialize main return value to 0
	if (name_node->name == "main" && retValue) {
		node->blockInsts.addInst(
			new MoveInstruction(newFunc, retValue, module->newConstInt(0)));
	}

	// 重置标签计数器（每个函数独立编号）
	nextLabelId = 0;

	block_node->needScope = false;

	result = ir_block(block_node);
	if (!result) {
		return false;
	}

	node->blockInsts.addInst(block_node->blockInsts);
	irCode.addInst(node->blockInsts);

	irCode.addInst(exitLabelInst);
	irCode.addInst(new ExitInstruction(newFunc, retValue));

	module->setCurrentFunction(nullptr);
	module->leaveScope();

	return true;
}

/// @brief 形式参数AST节点翻译成线性中间IR
/// 对于每个形参：创建局部变量，生成 move local = param 指令
bool IRGenerator::ir_function_formal_params(ast_node * node)
{
	if (!node) {
		return true;
	}

	Function * currentFunc = module->getCurrentFunction();
	std::vector<FormalParam *> & funcParams = currentFunc->getParams();

	for (size_t i = 0; i < node->sons.size(); i++) {
		ast_node * paramNode = node->sons[i];
		std::string paramName = paramNode->name;
		Type * paramType = paramNode->type;

		// Create local variable for parameter
		Value * localVar = module->newVarValue(paramType, paramName);

		// Generate move: localVar = formalParam
		node->blockInsts.addInst(
			new MoveInstruction(currentFunc, localVar, funcParams[i]));
	}

	return true;
}

/// @brief 语句块（含函数体）AST节点翻译成线性中间IR
bool IRGenerator::ir_block(ast_node * node)
{
	if (node->needScope) {
		module->enterScope();
	}

	for (auto pIter = node->sons.begin(); pIter != node->sons.end(); ++pIter) {
		ast_node * temp = ir_visit_ast_node(*pIter);
		if (!temp) {
			return false;
		}
		node->blockInsts.addInst(temp->blockInsts);
	}

	if (node->needScope) {
		module->leaveScope();
	}

	return true;
}

/// @brief return节点翻译成线性中间IR
bool IRGenerator::ir_return(ast_node * node)
{
	ast_node * right = nullptr;

	if (!node->sons.empty()) {
		ast_node * son_node = node->sons[0];
		right = ir_visit_ast_node(son_node);
		if (!right) {
			return false;
		}
	}

	Function * currentFunc = module->getCurrentFunction();

	if (right) {
		node->blockInsts.addInst(right->blockInsts);
		node->blockInsts.addInst(new MoveInstruction(currentFunc, currentFunc->getReturnValue(), right->val));
		node->val = right->val;
	} else {
		node->val = nullptr;
	}

	node->blockInsts.addInst(new GotoInstruction(currentFunc, currentFunc->getExitLabel()));

	return true;
}

/// @brief 类型叶子节点翻译成线性中间IR
bool IRGenerator::ir_leaf_node_type(ast_node * node)
{
	return true;
}

/// @brief 无符号整数字面量叶子节点翻译成线性中间IR
bool IRGenerator::ir_leaf_node_uint(ast_node * node)
{
	ConstInt * val = module->newConstInt((int32_t) node->integer_val);
	node->val = val;
	emitCondBranch(node);
	return true;
}

/// @brief 标识符叶子节点翻译成线性中间IR
bool IRGenerator::ir_leaf_node_var_id(ast_node * node)
{
	Value * val = module->findVarValue(node->name);
	node->val = val;
	emitCondBranch(node);
	return true;
}

/// @brief 关系/逻辑表达式产生结果值后，若设置了真假出口标签则发射条件分支
void IRGenerator::emitCondBranch(ast_node * node)
{
	if (node->trueExitLabel && node->falseExitLabel) {
		LabelInstruction * trueLbl = static_cast<LabelInstruction *>(node->trueExitLabel);
		LabelInstruction * falseLbl = static_cast<LabelInstruction *>(node->falseExitLabel);

		Value * condVal = node->val;
		// 如果条件不是i1类型（如常量1），需要先比较产生i1
		if (condVal && !condVal->getType()->isInt1Byte()) {
			CmpInstruction * cmpInst = new CmpInstruction(
				module->getCurrentFunction(), IRInstOperator::IRINST_OP_CMP_NE,
				condVal, module->newConstInt(0));
			node->blockInsts.addInst(cmpInst);
			condVal = cmpInst;
		}

		node->blockInsts.addInst(new BrCondInstruction(
			module->getCurrentFunction(), condVal, trueLbl, falseLbl));
	}
}

/// @brief 整数加法AST节点翻译成线性中间IR
bool IRGenerator::ir_add(ast_node * node)
{
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	BinaryInstruction * addInst = new BinaryInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_ADD_I,
		left->val, right->val, IntegerType::getTypeInt());

	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(addInst);
	node->val = addInst;
	emitCondBranch(node);
	return true;
}

/// @brief 整数减法AST节点翻译成线性中间IR
bool IRGenerator::ir_sub(ast_node * node)
{
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	BinaryInstruction * subInst = new BinaryInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_SUB_I,
		left->val, right->val, IntegerType::getTypeInt());

	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(subInst);
	node->val = subInst;
	emitCondBranch(node);
	return true;
}

/// @brief 赋值AST节点翻译成线性中间IR
bool IRGenerator::ir_assign(ast_node * node)
{
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	MoveInstruction * movInst = new MoveInstruction(module->getCurrentFunction(), left->val, right->val);

	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(movInst);
	node->val = movInst;

	return true;
}

/// @brief 变量声明语句节点翻译成线性中间IR
bool IRGenerator::ir_declare_statment(ast_node * node)
{
	for (auto & child: node->sons) {
		if (!ir_variable_declare(child)) {
			return false;
		}
		node->blockInsts.addInst(child->blockInsts);
	}
	return true;
}

/// @brief 变量声明节点翻译成线性中间IR
bool IRGenerator::ir_variable_declare(ast_node * node)
{
	Type * varType = node->sons[0]->type;
	ast_node * varDef = node->sons[1];

	if (varDef->node_type == ast_operator_type::AST_OP_ASSIGN) {
		// 带初始化: int x = expr
		std::string varName = varDef->sons[0]->name;

		// 翻译初始化表达式
		ast_node * initNode = ir_visit_ast_node(varDef->sons[1]);
		if (!initNode) return false;

		if (!module->getCurrentFunction()) {
			// 全局变量初始化：只支持常量表达式
			ConstInt * constVal = dynamic_cast<ConstInt *>(initNode->val);
			if (constVal) {
				Value * var = module->newVarValue(varType, varName);
				node->val = var;
				GlobalVariable * gv = dynamic_cast<GlobalVariable *>(var);
				if (gv) {
					gv->setInitValue(constVal->getVal());
				}
			} else {
				minic_log(LOG_ERROR, "全局变量初始化只支持常量表达式");
				return false;
			}
		} else {
			Value * var = module->newVarValue(varType, varName);
			node->val = var;
			node->blockInsts.addInst(initNode->blockInsts);
			node->blockInsts.addInst(
				new MoveInstruction(module->getCurrentFunction(), var, initNode->val));
		}
	} else {
		// 无初始化: int x
		node->val = module->newVarValue(varType, varDef->name);
	}

	return true;
}

/// @brief 函数调用AST节点翻译成线性中间IR
bool IRGenerator::ir_function_call(ast_node * node)
{
	std::vector<Value *> realParams;
	Function * currentFunc = module->getCurrentFunction();

	std::string funcName = node->sons[0]->name;
	int64_t lineno = node->sons[0]->line_no;
	ast_node * paramsNode = node->sons[1];

	auto calledFunction = module->findFunction(funcName);
	if (nullptr == calledFunction) {
		minic_log(LOG_ERROR, "函数(%s)未定义或声明", funcName.c_str());
		return false;
	}

	currentFunc->setExistFuncCall(true);

	if (paramsNode && !paramsNode->sons.empty()) {
		int32_t argsCount = (int32_t) paramsNode->sons.size();
		if (argsCount > currentFunc->getMaxFuncCallArgCnt()) {
			currentFunc->setMaxFuncCallArgCnt(argsCount);
		}
		for (auto son: paramsNode->sons) {
			ast_node * temp = ir_visit_ast_node(son);
			if (!temp) return false;
			realParams.push_back(temp->val);
			node->blockInsts.addInst(temp->blockInsts);
		}
	}

	if (realParams.size() != calledFunction->getParams().size()) {
		minic_log(LOG_ERROR, "第%lld行的被调用函数(%s)参数个数不一致", (long long) lineno, funcName.c_str());
		return false;
	}

	Type * type = calledFunction->getReturnType();
	FuncCallInstruction * funcCallInst = new FuncCallInstruction(currentFunc, calledFunction, realParams, type);
	node->blockInsts.addInst(funcCallInst);
	node->val = funcCallInst;
	emitCondBranch(node);

	return true;
}

/* ========== 算术运算符 ========== */

bool IRGenerator::ir_mul(ast_node * node) {
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	BinaryInstruction * mulInst = new BinaryInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_MUL_I,
		left->val, right->val, IntegerType::getTypeInt());

	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(mulInst);
	node->val = mulInst;
	emitCondBranch(node);
	return true;
}

bool IRGenerator::ir_div(ast_node * node) {
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	BinaryInstruction * divInst = new BinaryInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_DIV_I,
		left->val, right->val, IntegerType::getTypeInt());

	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(divInst);
	node->val = divInst;
	emitCondBranch(node);
	return true;
}

bool IRGenerator::ir_mod(ast_node * node) {
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	BinaryInstruction * modInst = new BinaryInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_MOD_I,
		left->val, right->val, IntegerType::getTypeInt());

	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(modInst);
	node->val = modInst;
	emitCondBranch(node);
	return true;
}

bool IRGenerator::ir_neg(ast_node * node) {
	ast_node * operand = ir_visit_ast_node(node->sons[0]);
	if (!operand) return false;

	ConstInt * zero = module->newConstInt(0);
	BinaryInstruction * negInst = new BinaryInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_SUB_I,
		zero, operand->val, IntegerType::getTypeInt());

	node->blockInsts.addInst(operand->blockInsts);
	node->blockInsts.addInst(negInst);
	node->val = negInst;
	emitCondBranch(node);
	return true;
}

/* ========== 关系运算符 ========== */

bool IRGenerator::ir_eq(ast_node * node) {
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	CmpInstruction * cmpInst = new CmpInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_CMP_EQ,
		left->val, right->val);

	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(cmpInst);
	node->val = cmpInst;
	emitCondBranch(node);
	return true;
}

bool IRGenerator::ir_ne(ast_node * node) {
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	CmpInstruction * cmpInst = new CmpInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_CMP_NE,
		left->val, right->val);

	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(cmpInst);
	node->val = cmpInst;
	emitCondBranch(node);
	return true;
}

bool IRGenerator::ir_lt(ast_node * node) {
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	CmpInstruction * cmpInst = new CmpInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_CMP_LT,
		left->val, right->val);

	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(cmpInst);
	node->val = cmpInst;
	emitCondBranch(node);
	return true;
}

bool IRGenerator::ir_gt(ast_node * node) {
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	CmpInstruction * cmpInst = new CmpInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_CMP_GT,
		left->val, right->val);

	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(cmpInst);
	node->val = cmpInst;
	emitCondBranch(node);
	return true;
}

bool IRGenerator::ir_le(ast_node * node) {
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	CmpInstruction * cmpInst = new CmpInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_CMP_LE,
		left->val, right->val);

	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(cmpInst);
	node->val = cmpInst;
	emitCondBranch(node);
	return true;
}

bool IRGenerator::ir_ge(ast_node * node) {
	ast_node * left = ir_visit_ast_node(node->sons[0]);
	ast_node * right = ir_visit_ast_node(node->sons[1]);
	if (!left || !right) return false;

	CmpInstruction * cmpInst = new CmpInstruction(
		module->getCurrentFunction(), IRInstOperator::IRINST_OP_CMP_GE,
		left->val, right->val);

	node->blockInsts.addInst(left->blockInsts);
	node->blockInsts.addInst(right->blockInsts);
	node->blockInsts.addInst(cmpInst);
	node->val = cmpInst;
	emitCondBranch(node);
	return true;
}

/* ========== 逻辑运算符（短路求值） ========== */

/// @brief 逻辑与 && 短路求值
/// e1 && e2: 若e1为假则跳过e2直接得0; 否则计算e2作为结果
/// 若父节点设置了真假出口标签（布尔上下文），则传播给子节点而非创建结果变量
bool IRGenerator::ir_land(ast_node * node)
{
	Function * currentFunc = module->getCurrentFunction();

	// 保存父节点设置的真假出口标签
	Value * parentTrue = node->trueExitLabel;
	Value * parentFalse = node->falseExitLabel;

	LabelInstruction * evalE2Lbl = newLabel();

	if (parentTrue && parentFalse) {
		// 布尔上下文：传播标签，短路求值直接跳转到父标签
		// e1为真则跳转到evalE2Lbl继续求值e2，为假则跳转到父假出口
		node->sons[0]->trueExitLabel = evalE2Lbl;
		node->sons[0]->falseExitLabel = parentFalse;

		ast_node * left = ir_visit_ast_node(node->sons[0]);
		if (!left) return false;
		node->blockInsts.addInst(left->blockInsts);

		// e1为真，进入e2
		node->blockInsts.addInst(evalE2Lbl);

		node->sons[0]->trueExitLabel = nullptr;
		node->sons[0]->falseExitLabel = nullptr;

		// e2: 真则跳转到父真出口，假则跳转到父假出口
		node->sons[1]->trueExitLabel = parentTrue;
		node->sons[1]->falseExitLabel = parentFalse;

		ast_node * right = ir_visit_ast_node(node->sons[1]);
		if (!right) return false;
		node->blockInsts.addInst(right->blockInsts);

		node->sons[1]->trueExitLabel = nullptr;
		node->sons[1]->falseExitLabel = nullptr;

		node->val = right->val;
	} else {
		// 值上下文：计算0/1结果值
		Value * resultVar = module->newVarValue(IntegerType::getTypeInt());

		LabelInstruction * trueLbl = newLabel();
		LabelInstruction * falseLbl = newLabel();
		LabelInstruction * exitLbl = newLabel();

		node->sons[0]->trueExitLabel = evalE2Lbl;
		node->sons[0]->falseExitLabel = falseLbl;

		ast_node * left = ir_visit_ast_node(node->sons[0]);
		if (!left) return false;
		node->blockInsts.addInst(left->blockInsts);

		// e1为真，进入e2
		node->blockInsts.addInst(evalE2Lbl);

		node->sons[0]->trueExitLabel = nullptr;
		node->sons[0]->falseExitLabel = nullptr;

		node->sons[1]->trueExitLabel = trueLbl;
		node->sons[1]->falseExitLabel = falseLbl;

		ast_node * right = ir_visit_ast_node(node->sons[1]);
		if (!right) return false;
		node->blockInsts.addInst(right->blockInsts);

		node->sons[1]->trueExitLabel = nullptr;
		node->sons[1]->falseExitLabel = nullptr;

		// 真出口：resultVar = 1
		node->blockInsts.addInst(trueLbl);
		node->blockInsts.addInst(new MoveInstruction(currentFunc, resultVar,
			module->newConstInt(1)));
		node->blockInsts.addInst(new GotoInstruction(currentFunc, exitLbl));

		// 假出口：resultVar = 0
		node->blockInsts.addInst(falseLbl);
		node->blockInsts.addInst(new MoveInstruction(currentFunc, resultVar,
			module->newConstInt(0)));

		// 出口
		node->blockInsts.addInst(exitLbl);
		node->val = resultVar;
	}

	return true;
}

/// @brief 逻辑或 || 短路求值
/// e1 || e2: 若e1为真则跳过e2直接得1; 否则计算e2作为结果
/// 若父节点设置了真假出口标签（布尔上下文），则传播给子节点而非创建结果变量
bool IRGenerator::ir_lor(ast_node * node)
{
	Function * currentFunc = module->getCurrentFunction();

	// 保存父节点设置的真假出口标签
	Value * parentTrue = node->trueExitLabel;
	Value * parentFalse = node->falseExitLabel;

	LabelInstruction * evalE2Lbl = newLabel();

	if (parentTrue && parentFalse) {
		// 布尔上下文：传播标签，短路求值直接跳转到父标签
		// e1为真则跳转到父真出口，为假则进入evalE2Lbl继续求值e2
		node->sons[0]->trueExitLabel = parentTrue;
		node->sons[0]->falseExitLabel = evalE2Lbl;

		ast_node * left = ir_visit_ast_node(node->sons[0]);
		if (!left) return false;
		node->blockInsts.addInst(left->blockInsts);

		node->sons[0]->trueExitLabel = nullptr;
		node->sons[0]->falseExitLabel = nullptr;

		// e1为假，进入e2
		node->blockInsts.addInst(evalE2Lbl);

		// e2: 真则跳转到父真出口，假则跳转到父假出口
		node->sons[1]->trueExitLabel = parentTrue;
		node->sons[1]->falseExitLabel = parentFalse;

		ast_node * right = ir_visit_ast_node(node->sons[1]);
		if (!right) return false;
		node->blockInsts.addInst(right->blockInsts);

		node->sons[1]->trueExitLabel = nullptr;
		node->sons[1]->falseExitLabel = nullptr;

		node->val = right->val;
	} else {
		// 值上下文：计算0/1结果值
		Value * resultVar = module->newVarValue(IntegerType::getTypeInt());

		LabelInstruction * trueLbl = newLabel();
		LabelInstruction * falseLbl = newLabel();
		LabelInstruction * exitLbl = newLabel();

		node->sons[0]->trueExitLabel = trueLbl;
		node->sons[0]->falseExitLabel = evalE2Lbl;

		ast_node * left = ir_visit_ast_node(node->sons[0]);
		if (!left) return false;
		node->blockInsts.addInst(left->blockInsts);

		node->sons[0]->trueExitLabel = nullptr;
		node->sons[0]->falseExitLabel = nullptr;

		// e1为假，进入e2
		node->blockInsts.addInst(evalE2Lbl);

		node->sons[1]->trueExitLabel = trueLbl;
		node->sons[1]->falseExitLabel = falseLbl;

		ast_node * right = ir_visit_ast_node(node->sons[1]);
		if (!right) return false;
		node->blockInsts.addInst(right->blockInsts);

		node->sons[1]->trueExitLabel = nullptr;
		node->sons[1]->falseExitLabel = nullptr;

		// 真出口：resultVar = 1
		node->blockInsts.addInst(trueLbl);
		node->blockInsts.addInst(new MoveInstruction(currentFunc, resultVar,
			module->newConstInt(1)));
		node->blockInsts.addInst(new GotoInstruction(currentFunc, exitLbl));

		// 假出口：resultVar = 0
		node->blockInsts.addInst(falseLbl);
		node->blockInsts.addInst(new MoveInstruction(currentFunc, resultVar,
			module->newConstInt(0)));

		// 出口
		node->blockInsts.addInst(exitLbl);
		node->val = resultVar;
	}

	return true;
}

/// @brief 逻辑非 ! 翻转真假出口
bool IRGenerator::ir_lnot(ast_node * node)
{
	// 翻转：真出口变假出口，假出口变真出口
	Value * origTrue = node->trueExitLabel;
	Value * origFalse = node->falseExitLabel;

	if (origTrue && origFalse) {
		// 在布尔上下文中，翻转标签
		node->sons[0]->trueExitLabel = origFalse;
		node->sons[0]->falseExitLabel = origTrue;
	} else {
		// 不在布尔上下文中，计算值并翻转（0变1，非0变0）
		// 这个情况由 emitCondBranch 已处理，但这里也需要处理值的情况
		node->sons[0]->trueExitLabel = nullptr;
		node->sons[0]->falseExitLabel = nullptr;
	}

	ast_node * operand = ir_visit_ast_node(node->sons[0]);
	if (!operand) return false;

	node->blockInsts.addInst(operand->blockInsts);

	if (!origTrue || !origFalse) {
		// 值上下文：计算 0 或 1 的 i32 结果
		// result = (val == 0) ? 1 : 0
		Function * func = module->getCurrentFunction();
		Value * resultVar = module->newVarValue(IntegerType::getTypeInt());
		LabelInstruction * trueLbl = newLabel();
		LabelInstruction * falseLbl = newLabel();
		LabelInstruction * exitLbl = newLabel();

		ConstInt * zero = module->newConstInt(0);
		CmpInstruction * cmpInst = new CmpInstruction(
			func, IRInstOperator::IRINST_OP_CMP_EQ,
			operand->val, zero);
		node->blockInsts.addInst(cmpInst);
		node->blockInsts.addInst(new BrCondInstruction(
			func, cmpInst, trueLbl, falseLbl));

		// 真出口：val==0，result = 1
		node->blockInsts.addInst(trueLbl);
		node->blockInsts.addInst(new MoveInstruction(func, resultVar,
			module->newConstInt(1)));
		node->blockInsts.addInst(new GotoInstruction(func, exitLbl));

		// 假出口：val!=0，result = 0
		node->blockInsts.addInst(falseLbl);
		node->blockInsts.addInst(new MoveInstruction(func, resultVar,
			module->newConstInt(0)));

		// 出口
		node->blockInsts.addInst(exitLbl);
		node->val = resultVar;
	} else {
		node->val = operand->val;
	}

	return true;
}

/* ========== 控制流 ========== */

/// @brief if / if-else 语句
/// 三个标签：trueLbl（真语句体入口）、falseLbl（假语句体入口）、exitLbl（出口）
bool IRGenerator::ir_if(ast_node * node)
{
	Function * currentFunc = module->getCurrentFunction();

	LabelInstruction * trueLbl = newLabel();
	LabelInstruction * falseLbl = newLabel();
	LabelInstruction * exitLbl = newLabel();

	// 设置条件表达式的真假出口
	node->sons[0]->trueExitLabel = trueLbl;
	node->sons[0]->falseExitLabel = falseLbl;

	// 翻译条件表达式
	ast_node * cond = ir_visit_ast_node(node->sons[0]);
	if (!cond) return false;
	node->blockInsts.addInst(cond->blockInsts);

	// 清除
	node->sons[0]->trueExitLabel = nullptr;
	node->sons[0]->falseExitLabel = nullptr;

	// 真语句体
	node->blockInsts.addInst(trueLbl);
	ast_node * trueStmt = (node->sons.size() > 1) ? node->sons[1] : nullptr;
	if (trueStmt) {
		ast_node * trueResult = ir_visit_ast_node(trueStmt);
		if (!trueResult) return false;
		node->blockInsts.addInst(trueResult->blockInsts);
	}
	// 真语句体执行完后跳转到出口（如果最后一条指令不是无条件跳转）
	auto &trueInsts = node->blockInsts.getInsts();
	if (trueInsts.empty() || trueInsts.back()->getOp() != IRInstOperator::IRINST_OP_GOTO) {
		node->blockInsts.addInst(new GotoInstruction(currentFunc, exitLbl));
	}

	// 假语句体
	node->blockInsts.addInst(falseLbl);
	ast_node * falseStmt = (node->sons.size() > 2) ? node->sons[2] : nullptr;
	if (falseStmt) {
		ast_node * falseResult = ir_visit_ast_node(falseStmt);
		if (!falseResult) return false;
		node->blockInsts.addInst(falseResult->blockInsts);
	}

	// 出口
	node->blockInsts.addInst(exitLbl);

	return true;
}

/// @brief while 循环
/// 三个标签：loopLbl（循环入口）、bodyLbl（循环体入口）、exitLbl（出口）
bool IRGenerator::ir_while(ast_node * node)
{
	Function * currentFunc = module->getCurrentFunction();

	LabelInstruction * loopLbl = newLabel();
	LabelInstruction * bodyLbl = newLabel();
	LabelInstruction * exitLbl = newLabel();

	// 将 break/continue 标签压栈
	breakLabelStack.push(exitLbl);
	continueLabelStack.push(loopLbl);

	// 跳转到循环入口
	node->blockInsts.addInst(new GotoInstruction(currentFunc, loopLbl));

	// 循环入口：计算条件
	node->blockInsts.addInst(loopLbl);

	// 设置条件表达式的真假出口
	node->sons[0]->trueExitLabel = bodyLbl;
	node->sons[0]->falseExitLabel = exitLbl;

	ast_node * cond = ir_visit_ast_node(node->sons[0]);
	if (!cond) return false;
	node->blockInsts.addInst(cond->blockInsts);

	// 清除
	node->sons[0]->trueExitLabel = nullptr;
	node->sons[0]->falseExitLabel = nullptr;

	// 循环体入口
	node->blockInsts.addInst(bodyLbl);

	// 翻译循环体
	ast_node * body = (node->sons.size() > 1) ? node->sons[1] : nullptr;
	if (body) {
		ast_node * bodyResult = ir_visit_ast_node(body);
		if (!bodyResult) return false;
		node->blockInsts.addInst(bodyResult->blockInsts);
	}

	// 跳转回循环入口
	node->blockInsts.addInst(new GotoInstruction(currentFunc, loopLbl));

	// 出口
	node->blockInsts.addInst(exitLbl);

	// 弹出 break/continue 标签
	breakLabelStack.pop();
	continueLabelStack.pop();

	return true;
}

/// @brief break 语句：跳转到最内层循环的出口
bool IRGenerator::ir_break(ast_node * node)
{
	if (breakLabelStack.empty()) {
		minic_log(LOG_ERROR, "break语句不在循环内");
		return false;
	}

	Function * currentFunc = module->getCurrentFunction();
	node->blockInsts.addInst(new GotoInstruction(currentFunc, breakLabelStack.top()));

	return true;
}

/// @brief continue 语句：跳转到最内层循环的入口
bool IRGenerator::ir_continue(ast_node * node)
{
	if (continueLabelStack.empty()) {
		minic_log(LOG_ERROR, "continue语句不在循环内");
		return false;
	}

	Function * currentFunc = module->getCurrentFunction();
	node->blockInsts.addInst(new GotoInstruction(currentFunc, continueLabelStack.top()));

	return true;
}

bool IRGenerator::ir_leaf_node_float(ast_node * node)
{
	// 浮点数暂不支持
	return true;
}
