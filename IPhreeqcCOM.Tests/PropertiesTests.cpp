#include "ComFixture.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
	void RoundTripBool(
		IPhreeqcCOM* obj,
		HRESULT (STDMETHODCALLTYPE IPhreeqcCOM::*getter)(VARIANT_BOOL*),
		HRESULT (STDMETHODCALLTYPE IPhreeqcCOM::*putter)(VARIANT_BOOL),
		VARIANT_BOOL expectedDefault)
	{
		VARIANT_BOOL value = VARIANT_FALSE;
		AssertSucceededHr((obj->*getter)(&value));
		Assert::AreEqual(static_cast<int>(expectedDefault), static_cast<int>(value));

		AssertSucceededHr((obj->*putter)(VARIANT_TRUE));
		AssertSucceededHr((obj->*getter)(&value));
		Assert::AreEqual(static_cast<int>(VARIANT_TRUE), static_cast<int>(value));

		AssertSucceededHr((obj->*putter)(VARIANT_FALSE));
		AssertSucceededHr((obj->*getter)(&value));
		Assert::AreEqual(static_cast<int>(VARIANT_FALSE), static_cast<int>(value));

		AssertSucceededHr((obj->*putter)(static_cast<VARIANT_BOOL>(1)));
		AssertSucceededHr((obj->*getter)(&value));
		Assert::AreEqual(static_cast<int>(VARIANT_FALSE), static_cast<int>(value), L"Only VARIANT_TRUE is treated as true");

		AssertHr(E_POINTER, (obj->*getter)(nullptr));
	}

	void RoundTripFileName(
		IPhreeqcCOM* obj,
		HRESULT (STDMETHODCALLTYPE IPhreeqcCOM::*getter)(BSTR*),
		HRESULT (STDMETHODCALLTYPE IPhreeqcCOM::*putter)(BSTR),
		const wchar_t* newName)
	{
		BSTR current = nullptr;
		AssertSucceededHr((obj->*getter)(&current));
		std::wstring original = TakeBstr(current);
		Assert::IsFalse(original.empty());

		BSTR replacement = AllocBstr(newName);
		AssertSucceededHr((obj->*putter)(replacement));
		SysFreeString(replacement);

		current = nullptr;
		AssertSucceededHr((obj->*getter)(&current));
		std::wstring updated = TakeBstr(current);
		Assert::AreEqual(newName, updated.c_str());

		BSTR empty = AllocBstr(L"");
		AssertSucceededHr((obj->*putter)(empty));
		SysFreeString(empty);
		current = nullptr;
		AssertSucceededHr((obj->*getter)(&current));
		std::wstring afterEmpty = TakeBstr(current);
		Assert::AreEqual(newName, afterEmpty.c_str(), L"Empty file names are ignored");

		AssertHr(E_POINTER, (obj->*getter)(nullptr));
	}
}

TEST_CLASS(PropertiesTests)
{
	ComSession session;

public:
	TEST_METHOD_INITIALIZE(Init)
	{
		session.Start();
	}

	TEST_METHOD_CLEANUP(Cleanup)
	{
		session.Stop();
	}

	TEST_METHOD(OutputFileOnDefaultRoundTripAndNull)
	{
		RoundTripBool(session.Obj(), &IPhreeqcCOM::get_OutputFileOn, &IPhreeqcCOM::put_OutputFileOn, VARIANT_FALSE);
	}

	TEST_METHOD(ErrorFileOnDefaultRoundTripAndNull)
	{
		RoundTripBool(session.Obj(), &IPhreeqcCOM::get_ErrorFileOn, &IPhreeqcCOM::put_ErrorFileOn, VARIANT_FALSE);
	}

	TEST_METHOD(LogFileOnDefaultRoundTripAndNull)
	{
		RoundTripBool(session.Obj(), &IPhreeqcCOM::get_LogFileOn, &IPhreeqcCOM::put_LogFileOn, VARIANT_FALSE);
	}

	TEST_METHOD(SelectedOutputFileOnDefaultRoundTripAndNull)
	{
		RoundTripBool(session.Obj(), &IPhreeqcCOM::get_SelectedOutputFileOn, &IPhreeqcCOM::put_SelectedOutputFileOn, VARIANT_FALSE);
	}

	TEST_METHOD(DumpFileOnDefaultRoundTripAndNull)
	{
		RoundTripBool(session.Obj(), &IPhreeqcCOM::get_DumpFileOn, &IPhreeqcCOM::put_DumpFileOn, VARIANT_FALSE);
	}

	TEST_METHOD(DumpStringOnDefaultRoundTripAndNull)
	{
		RoundTripBool(session.Obj(), &IPhreeqcCOM::get_DumpStringOn, &IPhreeqcCOM::put_DumpStringOn, VARIANT_FALSE);
	}

	TEST_METHOD(OutputStringOnDefaultRoundTripAndNull)
	{
		RoundTripBool(session.Obj(), &IPhreeqcCOM::get_OutputStringOn, &IPhreeqcCOM::put_OutputStringOn, VARIANT_FALSE);
	}

	TEST_METHOD(LogStringOnDefaultRoundTripAndNull)
	{
		RoundTripBool(session.Obj(), &IPhreeqcCOM::get_LogStringOn, &IPhreeqcCOM::put_LogStringOn, VARIANT_FALSE);
	}

	TEST_METHOD(ErrorStringOnDefaultRoundTripAndNull)
	{
		RoundTripBool(session.Obj(), &IPhreeqcCOM::get_ErrorStringOn, &IPhreeqcCOM::put_ErrorStringOn, VARIANT_TRUE);
	}

	TEST_METHOD(SelectedOutputStringOnDefaultRoundTripAndNull)
	{
		RoundTripBool(session.Obj(), &IPhreeqcCOM::get_SelectedOutputStringOn, &IPhreeqcCOM::put_SelectedOutputStringOn, VARIANT_FALSE);
	}

	TEST_METHOD(OutputFileNameDefaultRoundTripAndNull)
	{
		RoundTripFileName(session.Obj(), &IPhreeqcCOM::get_OutputFileName, &IPhreeqcCOM::put_OutputFileName, L"custom.out");
	}

	TEST_METHOD(ErrorFileNameDefaultRoundTripAndNull)
	{
		RoundTripFileName(session.Obj(), &IPhreeqcCOM::get_ErrorFileName, &IPhreeqcCOM::put_ErrorFileName, L"custom.err");
	}

	TEST_METHOD(LogFileNameDefaultRoundTripAndNull)
	{
		RoundTripFileName(session.Obj(), &IPhreeqcCOM::get_LogFileName, &IPhreeqcCOM::put_LogFileName, L"custom.log");
	}

	TEST_METHOD(DumpFileNameDefaultRoundTripAndNull)
	{
		RoundTripFileName(session.Obj(), &IPhreeqcCOM::get_DumpFileName, &IPhreeqcCOM::put_DumpFileName, L"custom.dump");
	}

	TEST_METHOD(SelectedOutputFileNameDefaultRoundTripAndNull)
	{
		RoundTripFileName(session.Obj(), &IPhreeqcCOM::get_SelectedOutputFileName, &IPhreeqcCOM::put_SelectedOutputFileName, L"custom.sel");
	}

	TEST_METHOD(CurrentSelectedOutputUserNumberDefaultSetAndInvalid)
	{
		LONG value = 0;
		AssertSucceededHr(session.Obj()->get_CurrentSelectedOutputUserNumber(&value));
		Assert::AreEqual(1L, value);

		AssertSucceededHr(session.Obj()->put_CurrentSelectedOutputUserNumber(2));
		AssertSucceededHr(session.Obj()->get_CurrentSelectedOutputUserNumber(&value));
		Assert::AreEqual(2L, value);

		AssertHr(E_INVALIDARG, session.Obj()->put_CurrentSelectedOutputUserNumber(-1));
		AssertSucceededHr(session.Obj()->get_CurrentSelectedOutputUserNumber(&value));
		Assert::AreEqual(2L, value);

		AssertHr(E_POINTER, session.Obj()->get_CurrentSelectedOutputUserNumber(nullptr));
	}

	TEST_METHOD(ColumnCountAndRowCountDefaultToZero)
	{
		LONG cols = -1;
		LONG rows = -1;
		AssertSucceededHr(session.Obj()->get_ColumnCount(&cols));
		AssertSucceededHr(session.Obj()->get_RowCount(&rows));
		Assert::AreEqual(0L, cols);
		Assert::AreEqual(0L, rows);
		AssertHr(E_POINTER, session.Obj()->get_ColumnCount(nullptr));
		AssertHr(E_POINTER, session.Obj()->get_RowCount(nullptr));
	}
};
