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
#include "FunctionCoverageFilter.hpp"

#include <regex>
#include <utility>

#include "Wildcards.hpp"
#include "CppCoverageException.hpp"
#include "Tools/Log.hpp"

namespace CppCoverage
{
	namespace
	{
		// Same separator as --unified_diff and --substitute_pdb_source_path.
		const wchar_t PatternSeparator = L'?';

		//-------------------------------------------------------------------------
		std::wstring NormalizeSeparators(std::wstring value)
		{
			for (auto& c : value)
			{
				if (c == L'/')
					c = L'\\';
			}
			return value;
		}

		//-------------------------------------------------------------------------
		// "file?function" -> {file, function}. Without a separator the whole
		// pattern is a function pattern applying to every source file.
		std::pair<std::wstring, std::wstring>
		SplitPattern(const std::wstring& pattern)
		{
			auto pos = pattern.find(PatternSeparator);

			if (pos == std::wstring::npos)
				return { std::wstring{}, pattern };

			return { pattern.substr(0, pos), pattern.substr(pos + 1) };
		}

		//-------------------------------------------------------------------------
		void ReplaceAll(std::wstring& str,
		                const std::wstring& from,
		                const std::wstring& to)
		{
			if (from.empty())
				return;
			size_t pos = 0;
			while ((pos = str.find(from, pos)) != std::wstring::npos)
			{
				str.replace(pos, from.size(), to);
				pos += to.size();
			}
		}

		//-------------------------------------------------------------------------
		// Function patterns must match the WHOLE undecorated name: a substring
		// rule would make "CBizClass::DebugDump" silently swallow
		// "CBizClass::DebugDumpWithLog" and shrink the denominator for reasons
		// the user never asked for.
		std::wregex BuildWholeNameRegex(const std::wstring& pattern)
		{
			// Same escaping rules as CppCoverage::Wildcards, except that '*'
			// is kept as a wildcard wherever it appears ('*' is not in
			// EscapedChars, so it survives the escaping loop).
			std::wstring regex = pattern;
			for (auto c : Wildcards::EscapedChars)
			{
				std::wstring escapedString{ c };
				ReplaceAll(regex, escapedString, L"\\" + escapedString);
			}
			ReplaceAll(regex, L"*", L".*");

			return std::wregex{ regex, std::regex::icase };
		}

		//-------------------------------------------------------------------------
		// MSVC undecorated names are fully qualified and carry the argument
		// list: "Sample::CBiz::Run(void)". Accept the name as written plus
		// progressively more convenient spellings, so all of these work:
		//   "Sample::CBiz::Run(void)"  "Sample::CBiz::Run()"  "Sample::CBiz::Run"
		//   "CBiz::Run"                "Run(void)"            "Run()"    "Run"
		// Every variant is still matched as a WHOLE string, so a short name
		// never silently swallows "RunWithLog" (see BuildWholeNameRegex).
		std::vector<std::wstring> BuildNameVariants(const std::wstring& functionName)
		{
			// Split "qualified name" / "argument list".
			std::wstring qualifiedName = functionName;
			std::wstring arguments;
			bool hasArguments = false;

			auto openParen = functionName.find(L'(');
			if (openParen != std::wstring::npos && functionName.back() == L')')
			{
				qualifiedName = functionName.substr(0, openParen);
				arguments = functionName.substr(openParen + 1,
				                                functionName.size() - openParen - 2);
				hasArguments = true;
			}

			// "(void)" and "()" mean the same thing in C++, so a filter may
			// spell either form.
			const bool isVoidArgumentList = (arguments == L"void");

			std::vector<std::wstring> baseNames{ qualifiedName };

			// Also offer the unqualified name: "Run" for "Sample::CBiz::Run".
			auto lastSeparator = qualifiedName.rfind(L"::");
			if (lastSeparator != std::wstring::npos)
				baseNames.push_back(qualifiedName.substr(lastSeparator + 2));

			std::vector<std::wstring> variants;
			for (const auto& baseName : baseNames)
			{
				variants.push_back(baseName);
				if (hasArguments)
				{
					variants.push_back(baseName + L"(" + arguments + L")");
					if (isVoidArgumentList)
						variants.push_back(baseName + L"()");
				}
			}

			return variants;
		}
	}

	//-------------------------------------------------------------------------
	struct FunctionCoverageFilter::Rule
	{
		// Empty means "any source file". File patterns keep the same
		// substring semantics as --sources / --excluded_sources so existing
		// patterns can be copied over.
		std::vector<Wildcards> fileWildcards;
		std::vector<std::wregex> functionRegexes;
	};

	//-------------------------------------------------------------------------
	FunctionCoverageFilter::FunctionCoverageFilter(
		const std::vector<std::wstring>& excludedFunctionPatterns)
	{
		for (const auto& pattern : excludedFunctionPatterns)
		{
			auto splitPattern = SplitPattern(pattern);
			const auto& filePattern = splitPattern.first;
			const auto& functionPattern = splitPattern.second;

			if (functionPattern.empty())
			{
				THROW(L"Invalid value for --excluded_functions: \"" + pattern +
				      L"\". The function pattern cannot be empty.");
			}

			auto rule = std::make_unique<Rule>();

			if (!filePattern.empty())
				rule->fileWildcards.emplace_back(
				    NormalizeSeparators(filePattern));

			// A pattern written with "(void)" must also match a name spelled
			// "()" and the other way round, so both sides are normalised: the
			// function name gets every spelling as a variant (BuildNameVariants)
			// and the pattern gets the mirror rule here.
			rule->functionRegexes.push_back(BuildWholeNameRegex(functionPattern));

			auto voidPattern = functionPattern;
			ReplaceAll(voidPattern, L"(void)", L"()");
			rule->functionRegexes.push_back(BuildWholeNameRegex(voidPattern));

			LOG_DEBUG << L"Excluded function pattern: " << pattern;
			rules_.push_back(std::move(rule));
		}
	}

	//-------------------------------------------------------------------------
	FunctionCoverageFilter::~FunctionCoverageFilter() = default;

	//-------------------------------------------------------------------------
	bool FunctionCoverageFilter::HasFilters() const
	{
		return !rules_.empty();
	}

	//-------------------------------------------------------------------------
	bool FunctionCoverageFilter::IsFunctionSelected(
		const std::wstring& sourceFile,
		const std::wstring& functionName) const
	{
		if (rules_.empty())
			return true;

		auto normalizedSourceFile = NormalizeSeparators(sourceFile);
		auto nameVariants = BuildNameVariants(functionName);

		for (const auto& rule : rules_)
		{
			bool fileMatches = rule->fileWildcards.empty();

			for (const auto& fileWildcard : rule->fileWildcards)
			{
				if (fileWildcard.Match(normalizedSourceFile))
				{
					fileMatches = true;
					break;
				}
			}
			if (!fileMatches)
				continue;

			for (const auto& functionRegex : rule->functionRegexes)
			{
				for (const auto& variant : nameVariants)
				{
					if (std::regex_match(variant, functionRegex))
					{
						LOG_DEBUG << L"Excluded function " << functionName
						          << L" of " << sourceFile;
						return false;
					}
				}
			}
		}

		return true;
	}
}
