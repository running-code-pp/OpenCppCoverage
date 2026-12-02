//// OpenCppCoverage is an open source code coverage for C++.
//// Copyright (C) 2017 OpenCppCoverage
////
//// This program is free software: you can redistribute it and/or modify
//// it under the terms of the GNU General Public License as published by
//// the Free Software Foundation, either version 3 of the License, or
//// any later version.
////
//// This program is distributed in the hope that it will be useful,
//// but WITHOUT ANY WARRANTY; without even the implied warranty of
//// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
//// GNU General Public License for more details.
////
//// You should have received a copy of the GNU General Public License
//// along with this program.  If not, see <http://www.gnu.org/licenses/>.

#include "stdafx.h"
#include "DebugInformationEnumerator.hpp"

#include <Windows.h>
#include <dbghelp.h>
#include <diacreate.h>
#include <dia2.h>
#include <atlbase.h>

#include <filesystem>
#include <boost/algorithm/string.hpp>

#include "tools/Log.hpp"

#include "CppCoverageException.hpp"

namespace CppCoverage
{
	namespace
	{
		//----------------------------------------------------------------------
		class DiaString
		{
		  public:
			DiaString() = default;
			DiaString(const DiaString&) = delete;
			DiaString(DiaString&&) = delete;

			DiaString& operator=(const DiaString&) = delete;
			DiaString& operator=(DiaString&&) = delete;

			~DiaString()
			{
				ReleaseMemory();
			}

			BSTR* operator&()
			{
				ReleaseMemory();
				return &str_;
			}

			operator std::wstring() const
			{
				if (!str_)
					return L"";
				return str_;
			}

		  private:
			void ReleaseMemory()
			{
				if (str_ != nullptr)
				{
					// Cannot call SysFreeString as dia generated invalid BSTR
					// for x64.
					LocalFree(str_ - 2);
					str_ = nullptr;
				}
			}

			BSTR str_ = nullptr;
		};

		//----------------------------------------------------------------------
		template <typename Value, typename Collection, typename Fct>
		void EnumerateCollection(Collection& collection, Fct fct)
		{
			CComPtr<Value> value;
			ULONG celtFetched;
			while (collection.Next(1, &value, &celtFetched) == S_OK &&
			       celtFetched == 1 && value != nullptr)
			{
				fct(*value);
				value = nullptr;
			}
		}

		//----------------------------------------------------------------------
		CComPtr<IDiaEnumSourceFiles> GetEnumSourceFiles(IDiaSession& session)
		{
			CComPtr<IDiaEnumTables> tables;
			if (session.getEnumTables(&tables) != S_OK || !tables)
				THROW("DIA: Cannot get tables");

			CComPtr<IDiaEnumSourceFiles> sourceFiles;

			EnumerateCollection<IDiaTable>(*tables, [&](IDiaTable& table) {
				if (!sourceFiles)
				{
					CComPtr<IDiaEnumSourceFiles> currentSourceFiles;
					if (table.QueryInterface(_uuidof(IDiaEnumSourceFiles),
					                         (void**)&currentSourceFiles) ==
					    S_OK)
					{
						sourceFiles = currentSourceFiles;
					}
				}
			});

			return sourceFiles;
		}

		//----------------------------------------------------------------------
		struct DiaLoadCallback : public IDiaLoadCallback
		{
			//------------------------------------------------------------------
			HRESULT STDMETHODCALLTYPE QueryInterface(
			    REFIID riid,
			    _COM_Outptr_ void __RPC_FAR* __RPC_FAR* ppvObject) override
			{
				if (!ppvObject)
					return E_POINTER;

				if (riid == IID_IDiaLoadCallback)
				{
					*ppvObject = this;
					return S_OK;
				}

				return E_NOINTERFACE;
			}

			//------------------------------------------------------------------
			ULONG STDMETHODCALLTYPE AddRef() override
			{
				return 1; // On stack
			}

			//------------------------------------------------------------------
			ULONG STDMETHODCALLTYPE Release() override
			{
				return 1; // On stack
			}

			//------------------------------------------------------------------
			HRESULT STDMETHODCALLTYPE NotifyDebugDir(BOOL fExecutable,
			                                         DWORD cbData,
			                                         BYTE* pbData) override
			{
				return S_OK;
			}

			//------------------------------------------------------------------
			HRESULT STDMETHODCALLTYPE NotifyOpenDBG(LPCOLESTR dbgPath,
			                                        HRESULT resultCode) override
			{
				return S_OK;
			}

			//------------------------------------------------------------------
			HRESULT STDMETHODCALLTYPE NotifyOpenPDB(LPCOLESTR pdbPath,
			                                        HRESULT resultCode) override
			{
				LOG_DEBUG << "Try to load pdb from " << pdbPath << ": "
				          << (resultCode == S_OK ? "Success" : "Failed");
				return S_OK;
			}

			//------------------------------------------------------------------
			HRESULT STDMETHODCALLTYPE RestrictRegistryAccess() override
			{
				return S_OK;
			}

			//------------------------------------------------------------------
			HRESULT STDMETHODCALLTYPE RestrictSymbolServerAccess() override
			{
				return S_OK;
			}
		};

		//----------------------------------------------------------------------
		CComPtr<IDiaDataSource>
		LoadDataForExe(const std::filesystem::path& path)
		{
			CComPtr<IDiaDataSource> sourcePtr;

			auto msDia = L"msdia140.dll";
			if (NoRegCoCreate(msDia,
			                  _uuidof(DiaSourceAlt),
			                  _uuidof(IDiaDataSource),
			                  (void**)&sourcePtr) != S_OK)
			{
				THROW(std::wstring(L"DIA: Cannot register dia. Make sure ") +
				      msDia + L" is in the current directory.");
			}

			DiaLoadCallback diaLoadCallback;
			if (!sourcePtr ||
			    sourcePtr->loadDataForExe(
			        path.wstring().c_str(), nullptr, &diaLoadCallback) != S_OK)
			{
				return nullptr;
			}
			return sourcePtr;
		}
	}

	//--------------------------------------------------------------------------
	DebugInformationEnumerator::DebugInformationEnumerator(
	    const std::vector<SubstitutePdbSourcePath>& substitutePdbSourcePaths,
	    bool functionNamesNeeded)
		: substitutePdbSourcePaths_{ substitutePdbSourcePaths }
		, functionNamesNeeded_{ functionNamesNeeded }
	{
	}

	//-------------------------------------------------------------------------
	bool
	DebugInformationEnumerator::Enumerate(const std::filesystem::path& path,
	                                      IDebugInformationHandler& handler)
	{
		auto sourcePtr = LoadDataForExe(path);

		if (!sourcePtr)
			return false;

		// Symbol indices are only meaningful inside one module's PDB.
		functionNameBySymbolIndex_.clear();

		CComPtr<IDiaSession> sessionPtr;
		if (sourcePtr->openSession(&sessionPtr) != S_OK || !sessionPtr)
			THROW("DIA: Cannot open session.");

		auto sourceFiles = GetEnumSourceFiles(*sessionPtr);
		if (!sourceFiles)
			THROW("DIA: cannot get SourceFiles");

		EnumerateCollection<IDiaSourceFile>(
		    *sourceFiles, [&](IDiaSourceFile& sourceFile) {
			    auto filename = GetSourceFileName(sourceFile);
			    if (handler.IsSourceFileSelected(filename))
			    {
				    lines_.clear();
				    EnumLines(*sessionPtr, sourceFile, handler);
				    handler.OnSourceFile(filename, lines_);
			    }
		    });
		return true;
	}

	//----------------------------------------------------------------------
	void
	DebugInformationEnumerator::EnumLines(IDiaSession& session,
	                                      IDiaSourceFile& sourceFile,
	                                      IDebugInformationHandler& handler)
	{
		CComPtr<IDiaEnumSymbols> symbols;
		if (sourceFile.get_compilands(&symbols) != S_OK || !symbols)
			THROW("DIA: Cannot get compilands");

		EnumerateCollection<IDiaSymbol>(*symbols, [&](IDiaSymbol& symbol) {
			CComPtr<IDiaEnumLineNumbers> lines;

			if (session.findLines(&symbol, &sourceFile, &lines) != S_OK ||
			    !lines)
			{
				THROW("DIA: Cannot find lines");
			}

			EnumerateCollection<IDiaLineNumber>(
			    *lines, [&](IDiaLineNumber& lineNumber) {
				    OnNewLine(session, lineNumber, handler);
			    });
		});
	}

	//----------------------------------------------------------------------
	void
	DebugInformationEnumerator::OnNewLine(IDiaSession& session,
	                                      IDiaLineNumber& lineNumber,
	                                      IDebugInformationHandler& handler)
	{
		DWORD linenum = 0;
		if (lineNumber.get_lineNumber(&linenum) != S_OK)
			THROW("DIA: Cannot get line number");

		// Skip invalid lines
		if (linenum != 0x00f00f00 && linenum != 0x00feefee)
		{
			// A line entry that is not a statement has no executable code.
			// In optimized builds these entries can point at switch jump tables
			// or other data inside .text; patching 0xCC there corrupts the data.
			BOOL isStatement = TRUE;
			if (lineNumber.get_statement(&isStatement) == S_OK && !isStatement)
				return;

			ULONGLONG virtualAddress = 0;
			if (lineNumber.get_virtualAddress(&virtualAddress) != S_OK)
				THROW("DIA: Cannot get virtual address");

			CComPtr<IDiaSymbol> symbol;
			if (session.findSymbolByVA(
			        virtualAddress, SymTagEnum::SymTagNull, &symbol) != S_OK ||
			    !symbol)
			{
				THROW("DIA: Cannot find symbol");
			}

			// Optimized modules can map a source line to non-code data, e.g.
			// a switch jump table emitted inside .text. Writing a 0xCC
			// breakpoint there corrupts the table and crashes the target.
			// Only keep addresses inside the containing function/thunk code
			// range.
			DWORD symbolTag = 0;
			if (symbol->get_symTag(&symbolTag) != S_OK)
				THROW("DIA: Cannot get symbol tag");
			if (symbolTag != SymTagEnum::SymTagFunction &&
			    symbolTag != SymTagEnum::SymTagThunk &&
			    symbolTag != SymTagEnum::SymTagPublicSymbol)
			{
				return;
			}

			DWORD symbolRva = 0;
			if (symbol->get_relativeVirtualAddress(&symbolRva) != S_OK)
				THROW("DIA: Cannot get symbol relative virtual address");

			ULONGLONG symbolLength = 0;
			if (symbol->get_length(&symbolLength) != S_OK)
				THROW("DIA: Cannot get symbol length");
			// When the size is known, the line address must be inside the
			// function code range. A line pointing outside (e.g. to a switch
			// jump table) must not receive a 0xCC breakpoint.
			if (symbolLength != 0 &&
			    (virtualAddress < symbolRva ||
			     virtualAddress >= symbolRva + symbolLength))
			{
				return;
			}

			unsigned long symIndex = 0;
			if (symbol->get_symIndexId(&symIndex) != S_OK)
				THROW("DIA: Cannot get symIndex");

			lines_.emplace_back(linenum,
			                    virtualAddress,
			                    symIndex,
			                    functionNamesNeeded_ ? GetFunctionName(*symbol)
			                                         : std::wstring{});
		}
	}

	//----------------------------------------------------------------------
	std::filesystem::path DebugInformationEnumerator::GetSourceFileName(
	    IDiaSourceFile& sourceFile) const
	{
		DiaString fileName;
		if (sourceFile.get_fileName(&fileName) != S_OK)
			THROW("DIA: Cannot get filename");
		std::wstring filenameStr = fileName;

		for (const auto& paths : substitutePdbSourcePaths_)
		{
			auto pdbStartPath = paths.GetPdbStartPath().wstring();

			if (boost::istarts_with(filenameStr, pdbStartPath))
			{
				auto startIndex = pdbStartPath.size();
				if (startIndex < filenameStr.size() && filenameStr[startIndex] == '\\')
					++startIndex;
				auto remainingPath = filenameStr.substr(startIndex);
				filenameStr = (paths.GetLocalPath() / remainingPath).wstring();
				break;
			}
		}

		return filenameStr;
	}

	//----------------------------------------------------------------------
	std::wstring DebugInformationEnumerator::GetFunctionName(IDiaSymbol& symbol) const
	{
		unsigned long symIndex = 0;
		if (symbol.get_symIndexId(&symIndex) != S_OK)
			return std::wstring{};

		auto it = functionNameBySymbolIndex_.find(symIndex);
		if (it != functionNameBySymbolIndex_.end())
			return it->second;

		// Ask DIA for a human readable name. Plain get_undecoratedName returns
		// "void __cdecl Sample::Run(void)", which nobody would write in a
		// filter: drop the return type and the calling convention keywords to
		// get "Sample::Run(void)". The filter also accepts the same name
		// without arguments (see FunctionCoverageFilter).
		//
		// DiaString handles the release of DIA allocated BSTR (see above):
		// SysFreeString must not be used with them on x64.
		DiaString undecoratedName;
		std::wstring functionName;
		if (symbol.get_undecoratedNameEx(
		        UNDNAME_NO_FUNCTION_RETURNS | UNDNAME_NO_MS_KEYWORDS,
		        &undecoratedName) == S_OK)
		{
			functionName = undecoratedName;
		}

		if (functionName.empty())
		{
			DiaString name;
			if (symbol.get_name(&name) == S_OK)
				functionName = name;
		}

		functionNameBySymbolIndex_.emplace(symIndex, functionName);
		return functionName;
	}
}
