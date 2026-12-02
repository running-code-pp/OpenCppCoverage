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

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "CppCoverageExport.hpp"

namespace CppCoverage
{
	//-------------------------------------------------------------------------
	// Excludes every line belonging to a matching function. Excluded functions
	// receive neither a breakpoint nor an entry in the coverage data, so they
	// disappear from the numerator and from the denominator alike.
	//
	// A pattern has the form "<filePattern>?<functionPattern>":
	//   - functionPattern is matched against the whole undecorated function
	//     name ("CBizClass::DebugDump(int)"), case insensitive, '*' = any run
	//     of characters. No implicit trailing '*': "DebugDump" does not match
	//     "DebugDumpWithLog".
	//   - filePattern is optional and matched against the source file path
	//     with the same substring semantics as --sources; when omitted the
	//     rule applies to every file.
	class CPPCOVERAGE_DLL FunctionCoverageFilter
	{
	  public:
		explicit FunctionCoverageFilter(
		    const std::vector<std::wstring>& excludedFunctionPatterns);
		~FunctionCoverageFilter();

		bool HasFilters() const;
		bool IsFunctionSelected(const std::wstring& sourceFile,
		                        const std::wstring& functionName) const;

	  private:
		FunctionCoverageFilter(const FunctionCoverageFilter&) = delete;
		FunctionCoverageFilter& operator=(const FunctionCoverageFilter&) =
		    delete;

		struct Rule;
		std::vector<std::unique_ptr<Rule>> rules_;
	};
}
