// OpenCppCoverage is an open source code coverage for C++.
// Copyright (C) 2017 OpenCppCoverage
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

#include <filesystem>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "CppCoverageExport.hpp"
#include "SubstitutePdbSourcePath.hpp"

struct IDiaSession;
struct IDiaLineNumber;
struct IDiaSourceFile;
struct IDiaSymbol;

namespace CppCoverage
{
	//-------------------------------------------------------------------------
	class IDebugInformationHandler
	{
	  public:
		struct Line
		{
			Line(unsigned long lineNumber,
			     int64_t virtualAddress,
			     unsigned long symbolIndex,
			     std::wstring functionName)
			    : lineNumber_{lineNumber},
			      symbolIndex_{symbolIndex},
			      virtualAddress_{virtualAddress},
			      functionName_{std::move(functionName)}
			{
			}
			Line(const Line&) = default;

			Line& operator=(const Line&) = default;

			unsigned long lineNumber_;
			unsigned long symbolIndex_;
			int64_t virtualAddress_;
			// Undecorated name of the function containing this line
			// ("CBizClass::DebugDump(int)"). Empty when DIA has no name.
			std::wstring functionName_;
		};

		virtual ~IDebugInformationHandler() = default;
		virtual bool IsSourceFileSelected(const std::filesystem::path&) = 0;
		virtual void OnSourceFile(const std::filesystem::path&,
		                          const std::vector<Line>&) = 0;
	};

	//-------------------------------------------------------------------------
	class CPPCOVERAGE_DLL DebugInformationEnumerator
	{
	  public:
		// functionNamesNeeded enables the extra DIA name query. It is off by
		// default so runs that do not use --excluded_functions keep their
		// previous behaviour and cost.
		explicit DebugInformationEnumerator(
		    const std::vector<SubstitutePdbSourcePath>&,
		    bool functionNamesNeeded = false);
		bool Enumerate(const std::filesystem::path&,
		               IDebugInformationHandler&);

	  private:
		void
		EnumLines(IDiaSession&, IDiaSourceFile&, IDebugInformationHandler&);
		void
		OnNewLine(IDiaSession&, IDiaLineNumber&, IDebugInformationHandler&);

		std::filesystem::path
		GetSourceFileName(IDiaSourceFile&) const;
		std::wstring GetFunctionName(IDiaSymbol&) const;

		std::vector<IDebugInformationHandler::Line> lines_;
		const std::vector<SubstitutePdbSourcePath> substitutePdbSourcePaths_;
		const bool functionNamesNeeded_;
		// DIA function names are queried once per symbol and reused for every
		// line of that function. Cleared for each module.
		mutable std::unordered_map<unsigned long, std::wstring>
		    functionNameBySymbolIndex_;
	};
}
