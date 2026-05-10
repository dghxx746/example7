///
/// @file ArrayType.h
/// @brief 数组类型描述类
///
#pragma once

#include "Type.h"
#include "StorageSet.h"

///
/// @brief 数组类型
///
class ArrayType : public Type {

	///
	/// @brief Hash用结构体
	///
	struct ArrayTypeHasher final {
		size_t operator()(const ArrayType & type) const noexcept
		{
			size_t h1 = std::hash<const Type *>{}(type.getElementType());
			size_t h2 = std::hash<int32_t>{}(type.getElementCount());
			return h1 ^ (h2 << 1);
		}
	};

	///
	/// @brief 判断两者相等的结构体
	///
	struct ArrayTypeEqual final {
		size_t operator()(const ArrayType & lhs, const ArrayType & rhs) const noexcept
		{
			return lhs.getElementType() == rhs.getElementType() &&
				   lhs.getElementCount() == rhs.getElementCount();
		}
	};

public:
	///
	/// @brief 构造函数
	/// @param elementType 元素类型
	/// @param elementCount 元素个数
	///
	explicit ArrayType(const Type * elementType, int32_t elementCount)
		: Type(ArrayTyID), elementType(elementType), elementCount(elementCount)
	{}

	///
	/// @brief 获取元素类型
	/// @return const Type*
	///
	[[nodiscard]] const Type * getElementType() const
	{
		return elementType;
	}

	///
	/// @brief 获取当前维度的元素个数
	/// @return int32_t
	///
	[[nodiscard]] int32_t getElementCount() const
	{
		return elementCount;
	}

	///
	/// @brief 递归计算总元素个数
	/// @return int32_t
	///
	[[nodiscard]] int32_t getTotalElementCount() const
	{
		if (elementType->isArrayType()) {
			Instanceof(arrType, const ArrayType *, elementType);
			return elementCount * arrType->getTotalElementCount();
		}
		return elementCount;
	}

	///
	/// @brief 获取数组类型单例
	/// @param elementType 元素类型
	/// @param elementCount 元素个数
	/// @return const ArrayType*
	///
	static const ArrayType * get(const Type * elementType, int32_t elementCount)
	{
		static StorageSet<ArrayType, ArrayTypeHasher, ArrayTypeEqual> storageSet;
		return storageSet.get(elementType, elementCount);
	}

	///
	/// @brief 获取类型大小（字节）
	/// @return int32_t
	///
	[[nodiscard]] int32_t getSize() const override
	{
		return elementCount * elementType->getSize();
	}

	///
	/// @brief 转换为IR字符串
	/// @return std::string
	///
	[[nodiscard]] std::string toString() const override
	{
		return "[" + std::to_string(elementCount) + " x " + elementType->toString() + "]";
	}

	///
	/// @brief 获取最内层基础元素类型
	/// @return const Type*
	///
	[[nodiscard]] const Type * getBaseType() const
	{
		const Type * t = elementType;
		while (t->isArrayType()) {
			Instanceof(arr, const ArrayType *, t);
			t = arr->getElementType();
		}
		return t;
	}

	///
	/// @brief 获取维度后缀字符串 如 [4][2]
	/// @return std::string
	///
	[[nodiscard]] std::string getDimsString() const
	{
		std::string dims = "[" + std::to_string(elementCount) + "]";
		if (elementType->isArrayType()) {
			Instanceof(arr, const ArrayType *, elementType);
			dims += arr->getDimsString();
		}
		return dims;
	}

private:
	///
	/// @brief 元素类型
	///
	const Type * elementType;

	///
	/// @brief 元素个数
	///
	int32_t elementCount;
};
