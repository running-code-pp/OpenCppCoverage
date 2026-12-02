// OpenCppCoverage is an open source code coverage for C++.
// Copyright (C) 2014 OpenCppCoverage
//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// any later version.
//
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU General Public License for more details.
//
// You should have received a copy of the GNU General Public License
// along with this program.  If not, see <http://www.gnu.org/licenses/>.

#include "stdafx.h"

#include "CppCoverage/FunctionCoverageFilter.hpp"
#include "CppCoverage/CppCoverageException.hpp"

namespace cov = CppCoverage;

namespace CppCoverageTest
{
	//-------------------------------------------------------------------------
	TEST(FunctionCoverageFilterTest, NoRuleSelectsEverything)
	{
		cov::FunctionCoverageFilter filter{ {} };

		ASSERT_FALSE(filter.HasFilters());
		ASSERT_TRUE(filter.IsFunctionSelected(
		    L"C:\\src\\Biz.cpp", L"CBizClass::DebugDump(int)"));
	}

	//-------------------------------------------------------------------------
	// Without a wildcard the name must match exactly, so a short pattern does
	// not silently swallow every function whose name starts the same way.
	TEST(FunctionCoverageFilterTest, PatternWithoutStarMatchesWholeNameOnly)
	{
		cov::FunctionCoverageFilter filter{ { L"Func" } };

		ASSERT_FALSE(filter.IsFunctionSelected(L"C:\\src\\A.cpp", L"Func"));
		ASSERT_TRUE(filter.IsFunctionSelected(L"C:\\src\\A.cpp", L"FuncWithLog"));
		ASSERT_TRUE(filter.IsFunctionSelected(L"C:\\src\\A.cpp", L"Func()"));
	}

	//-------------------------------------------------------------------------
	// A trailing star is an explicit request for prefix matching.
	TEST(FunctionCoverageFilterTest, TrailingStarMatchesPrefix)
	{
		cov::FunctionCoverageFilter filter{ { L"CBizClass::DebugDump*" } };

		ASSERT_TRUE(filter.HasFilters());
		ASSERT_FALSE(filter.IsFunctionSelected(
		    L"C:\\src\\Biz.cpp", L"CBizClass::DebugDump(int)"));
		ASSERT_FALSE(filter.IsFunctionSelected(
		    L"C:\\src\\Biz.cpp", L"CBizClass::DebugDumpWithLog(int)"));
		ASSERT_TRUE(filter.IsFunctionSelected(
		    L"C:\\src\\Biz.cpp", L"CBizClass::Normal()"));
	}

	//-------------------------------------------------------------------------
	TEST(FunctionCoverageFilterTest, FunctionOnlyPatternAppliesToEveryFile)
	{
		cov::FunctionCoverageFilter filter{ { L"*DebugDump*" } };

		ASSERT_FALSE(filter.IsFunctionSelected(
		    L"C:\\src\\Biz.cpp", L"CBizClass::DebugDump(int)"));
		ASSERT_FALSE(filter.IsFunctionSelected(
		    L"D:\\other\\Another.cpp", L"CBase::DebugDump()"));
		ASSERT_TRUE(filter.IsFunctionSelected(
		    L"C:\\src\\Biz.cpp", L"CBizClass::Normal()"));
	}

	//-------------------------------------------------------------------------
	TEST(FunctionCoverageFilterTest, FilePatternRestrictsTheRule)
	{
		cov::FunctionCoverageFilter filter{
		    { L"*Biz.cpp?*DebugDump*" } };

		ASSERT_FALSE(filter.IsFunctionSelected(
		    L"C:\\src\\Biz.cpp", L"CBizClass::DebugDump(int)"));
		// Same function in another file is not excluded.
		ASSERT_TRUE(filter.IsFunctionSelected(
		    L"C:\\src\\Other.cpp", L"CBizClass::DebugDump(int)"));
	}

	//-------------------------------------------------------------------------
	TEST(FunctionCoverageFilterTest, FilePatternAcceptsForwardSlash)
	{
		cov::FunctionCoverageFilter filter{
		    { L"*src/Biz.cpp?*DebugDump*" } };

		ASSERT_FALSE(filter.IsFunctionSelected(
		    L"C:/src/Biz.cpp", L"CBizClass::DebugDump(int)"));
	}

	//-------------------------------------------------------------------------
	TEST(FunctionCoverageFilterTest, MatchingIsCaseInsensitive)
	{
		cov::FunctionCoverageFilter filter{
		    { L"*biz.cpp?cBizClass::debugdump*" } };

		ASSERT_FALSE(filter.IsFunctionSelected(
		    L"C:\\src\\Biz.cpp", L"CBizClass::DebugDump(int)"));
	}

	//-------------------------------------------------------------------------
	TEST(FunctionCoverageFilterTest, SeveralRulesAreOrCombined)
	{
		cov::FunctionCoverageFilter filter{
		    { L"*A.cpp?FuncA*", L"FuncB*" } };

		ASSERT_FALSE(filter.IsFunctionSelected(L"C:\\src\\A.cpp", L"FuncA()"));
		ASSERT_FALSE(filter.IsFunctionSelected(L"C:\\src\\B.cpp", L"FuncB()"));
		ASSERT_TRUE(filter.IsFunctionSelected(L"C:\\src\\B.cpp", L"FuncC()"));
	}

	//-------------------------------------------------------------------------
	TEST(FunctionCoverageFilterTest, TemplateArgumentsAreMatchedLiterally)
	{
		cov::FunctionCoverageFilter filter{ { L"*Queue<int>::Drain*" } };

		ASSERT_FALSE(filter.IsFunctionSelected(
		    L"C:\\src\\Queue.h", L"CQueue<int>::Drain()"));
		ASSERT_TRUE(filter.IsFunctionSelected(
		    L"C:\\src\\Queue.h", L"CQueue<int>::Fill()"));
	}

	//-------------------------------------------------------------------------
	TEST(FunctionCoverageFilterTest, EmptyFunctionPatternThrows)
	{
		ASSERT_THROW(cov::FunctionCoverageFilter{ { L"*Biz.cpp?" } },
		             cov::CppCoverageException);
	}

	//-------------------------------------------------------------------------
	TEST(FunctionCoverageFilterTest, EmptyFunctionNameFromDiaStaysSelected)
	{
		cov::FunctionCoverageFilter filter{ { L"CBizClass::DebugDump*" } };

		// A line whose symbol has no name must not be dropped by accident.
		ASSERT_TRUE(filter.IsFunctionSelected(L"C:\\src\\Biz.cpp", L""));
	}
}
