#include "ComFixture.h"
#include "EventSink.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
	const wchar_t kCallbackInput[] =
		L"SOLUTION 1\n"
		L"    pH 7\n"
		L"    Na 1\n"
		L"    Cl 1\n"
		L"SELECTED_OUTPUT\n"
		L"    -reset false\n"
		L"USER_PUNCH\n"
		L"    -headings year\n"
		L"    10 PUNCH CALLBACK(1, 2, \"Year\")\n"
		L"END\n";

	double RunCallbackAndReadPunch(ComSession& session, VARTYPE returnType, double returnValue)
	{
		session.LoadDatabase();

		CallbackSink* sink = new CallbackSink();
		sink->SetReturn(returnType, returnValue);
		DWORD cookie = 0;
		AssertSucceededHr(AdviseCallback(session.Obj(), sink, &cookie));

		BSTR input = AllocBstr(kCallbackInput);
		LONG retval = -1;
		HRESULT hr = session.Obj()->RunString(input, &retval);
		SysFreeString(input);

		int fires = sink->FireCount();
		std::wstring last = sink->LastString();
		UnadviseCallback(session.Obj(), cookie);
		sink->Release();

		AssertSucceededHr(hr);
		Assert::AreEqual(0L, retval);
		Assert::IsTrue(fires > 0);
		Assert::AreEqual(L"Year", last.c_str());

		LONG cols = 0;
		AssertSucceededHr(session.Obj()->get_ColumnCount(&cols));
		Assert::IsTrue(cols > 0);

		VARIANT value;
		VariantInit(&value);
		AssertSucceededHr(session.Obj()->GetSelectedOutputValue(1, cols - 1, &value));
		VARIANT asDouble;
		VariantInit(&asDouble);
		AssertSucceededHr(VariantChangeType(&asDouble, &value, 0, VT_R8));
		double punched = asDouble.dblVal;
		VariantClear(&asDouble);
		VariantClear(&value);
		return punched;
	}
}

TEST_CLASS(CallbackTests)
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

	TEST_METHOD(CallbackVtR8IsPunched)
	{
		Assert::AreEqual(2012.0, RunCallbackAndReadPunch(session, VT_R8, 2012.0), 1e-12);
	}

	TEST_METHOD(CallbackVtR4IsConverted)
	{
		Assert::AreEqual(12.5, RunCallbackAndReadPunch(session, VT_R4, 12.5), 1e-5);
	}

	TEST_METHOD(CallbackVtI2IsConverted)
	{
		Assert::AreEqual(7.0, RunCallbackAndReadPunch(session, VT_I2, 7.0), 1e-12);
	}

	TEST_METHOD(CallbackVtI4IsConverted)
	{
		Assert::AreEqual(42.0, RunCallbackAndReadPunch(session, VT_I4, 42.0), 1e-12);
	}

	TEST_METHOD(CallbackUnexpectedVartypeYieldsZero)
	{
		Assert::AreEqual(0.0, RunCallbackAndReadPunch(session, VT_BSTR, 99.0), 1e-12);
	}

	TEST_METHOD(CallbackVtI8UsesCurrentIValQuirk)
	{
		session.LoadDatabase();

		CallbackSink* sink = new CallbackSink();
		DWORD cookie = 0;
		AssertSucceededHr(AdviseCallback(session.Obj(), sink, &cookie));

		// Override Invoke return by setting VT_I8 with a value whose low 16 bits differ.
		sink->SetReturn(VT_I8, 70000.0);

		BSTR input = AllocBstr(kCallbackInput);
		LONG retval = -1;
		AssertSucceededHr(session.Obj()->RunString(input, &retval));
		SysFreeString(input);
		Assert::AreEqual(0L, retval);
		Assert::IsTrue(sink->FireCount() > 0);

		UnadviseCallback(session.Obj(), cookie);
		sink->Release();

		LONG cols = 0;
		AssertSucceededHr(session.Obj()->get_ColumnCount(&cols));
		VARIANT value;
		VariantInit(&value);
		AssertSucceededHr(session.Obj()->GetSelectedOutputValue(1, cols - 1, &value));
		VARIANT asDouble;
		VariantInit(&asDouble);
		AssertSucceededHr(VariantChangeType(&asDouble, &value, 0, VT_R8));

		VARIANT i8;
		VariantInit(&i8);
		i8.vt = VT_I8;
		i8.llVal = 70000;
		double expectedQuirk = static_cast<double>(i8.iVal);
		Assert::AreEqual(expectedQuirk, asDouble.dblVal, 1e-12);
		Assert::AreNotEqual(70000.0, asDouble.dblVal);

		VariantClear(&asDouble);
		VariantClear(&value);
	}
};
