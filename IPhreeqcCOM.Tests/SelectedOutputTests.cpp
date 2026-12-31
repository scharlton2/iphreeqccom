#include "ComFixture.h"

using namespace Microsoft::VisualStudio::CppUnitTestFramework;

namespace
{
	std::wstring VariantToString(const VARIANT& value)
	{
		VARIANT copy;
		VariantInit(&copy);
		HRESULT hr = VariantChangeType(&copy, const_cast<VARIANT*>(&value), 0, VT_BSTR);
		std::wstring text;
		if (SUCCEEDED(hr) && copy.bstrVal)
		{
			text = copy.bstrVal;
		}
		VariantClear(&copy);
		return text;
	}

	void AssertVariantsMatch(const VARIANT& left, const VARIANT& right)
	{
		Assert::AreEqual(VariantToString(left).c_str(), VariantToString(right).c_str());
	}
}

TEST_CLASS(SelectedOutputTests)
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

	TEST_METHOD(RowAndColumnCountAfterSelectedOutput)
	{
		session.LoadDatabase();
		Assert::AreEqual(0L, session.RunSelectedOutput());

		LONG cols = 0;
		LONG rows = 0;
		AssertSucceededHr(session.Obj()->get_ColumnCount(&cols));
		AssertSucceededHr(session.Obj()->get_RowCount(&rows));
		Assert::IsTrue(cols > 0);
		Assert::IsTrue(rows > 1);
	}

	TEST_METHOD(GetSelectedOutputValueHeadersAndData)
	{
		session.LoadDatabase();
		Assert::AreEqual(0L, session.RunSelectedOutput());

		LONG cols = 0;
		AssertSucceededHr(session.Obj()->get_ColumnCount(&cols));

		VARIANT header;
		VariantInit(&header);
		AssertSucceededHr(session.Obj()->GetSelectedOutputValue(0, 0, &header));
		Assert::AreEqual(static_cast<int>(VT_BSTR), static_cast<int>(header.vt));
		Assert::IsFalse(VariantToString(header).empty());
		VariantClear(&header);

		bool sawDouble = false;
		bool sawLong = false;
		for (LONG col = 0; col < cols; ++col)
		{
			VARIANT value;
			VariantInit(&value);
			AssertSucceededHr(session.Obj()->GetSelectedOutputValue(1, col, &value));
			if (value.vt == VT_R8)
			{
				sawDouble = true;
			}
			if (value.vt == VT_I4)
			{
				sawLong = true;
			}
			VariantClear(&value);
		}
		Assert::IsTrue(sawDouble || sawLong, L"Expected numeric selected-output values");
		for (LONG col = 0; col < cols; ++col)
		{
			VARIANT headerValue;
			VARIANT dataValue;
			VariantInit(&headerValue);
			VariantInit(&dataValue);
			AssertSucceededHr(session.Obj()->GetSelectedOutputValue(0, col, &headerValue));
			AssertSucceededHr(session.Obj()->GetSelectedOutputValue(1, col, &dataValue));
			Assert::AreEqual(static_cast<int>(VT_BSTR), static_cast<int>(headerValue.vt));
			Assert::IsTrue(dataValue.vt == VT_R8 || dataValue.vt == VT_I4 || dataValue.vt == VT_BSTR || dataValue.vt == VT_EMPTY);
			VariantClear(&headerValue);
			VariantClear(&dataValue);
		}
	}

	TEST_METHOD(GetSelectedOutputValueOutOfRange)
	{
		session.LoadDatabase();
		Assert::AreEqual(0L, session.RunSelectedOutput());

		VARIANT value;
		VariantInit(&value);
		AssertHr(E_INVALIDARG, session.Obj()->GetSelectedOutputValue(999, 0, &value));
		Assert::AreEqual(static_cast<int>(VT_EMPTY), static_cast<int>(value.vt));
		VariantClear(&value);

		VariantInit(&value);
		AssertHr(E_INVALIDARG, session.Obj()->GetSelectedOutputValue(0, 999, &value));
		Assert::AreEqual(static_cast<int>(VT_EMPTY), static_cast<int>(value.vt));
		VariantClear(&value);
	}

	TEST_METHOD(GetSelectedOutputValueWithoutSelectedOutputCharacterizesQuirk)
	{
		VARIANT value;
		VariantInit(&value);
		HRESULT hr = session.Obj()->GetSelectedOutputValue(0, 0, &value);
		AssertSucceededHr(hr, L"Current COM.cpp maps missing selected output to S_OK");
		Assert::AreEqual(static_cast<int>(VT_EMPTY), static_cast<int>(value.vt));
		VariantClear(&value);
	}

	TEST_METHOD(GetSelectedOutputArrayMatchesValues)
	{
		session.LoadDatabase();
		Assert::AreEqual(0L, session.RunSelectedOutput());

		LONG cols = 0;
		LONG rows = 0;
		AssertSucceededHr(session.Obj()->get_ColumnCount(&cols));
		AssertSucceededHr(session.Obj()->get_RowCount(&rows));

		VARIANT array;
		VariantInit(&array);
		AssertSucceededHr(session.Obj()->GetSelectedOutputArray(&array));
		Assert::AreEqual(static_cast<int>(VT_ARRAY | VT_VARIANT), static_cast<int>(array.vt));
		Assert::AreEqual(2u, SafeArrayGetDim(array.parray));

		LONG rowLower = 0, rowUpper = 0, colLower = 0, colUpper = 0;
		AssertSucceededHr(SafeArrayGetLBound(array.parray, 1, &rowLower));
		AssertSucceededHr(SafeArrayGetUBound(array.parray, 1, &rowUpper));
		AssertSucceededHr(SafeArrayGetLBound(array.parray, 2, &colLower));
		AssertSucceededHr(SafeArrayGetUBound(array.parray, 2, &colUpper));
		Assert::AreEqual(0L, rowLower);
		Assert::AreEqual(0L, colLower);
		Assert::AreEqual(rows - 1, rowUpper);
		Assert::AreEqual(cols - 1, colUpper);

		for (LONG row = 0; row < rows; ++row)
		{
			for (LONG col = 0; col < cols; ++col)
			{
				VARIANT cell;
				VariantInit(&cell);
				LONG index[2] = { row, col };
				AssertSucceededHr(SafeArrayGetElement(array.parray, index, &cell));

				VARIANT direct;
				VariantInit(&direct);
				AssertSucceededHr(session.Obj()->GetSelectedOutputValue(row, col, &direct));
				AssertVariantsMatch(cell, direct);
				VariantClear(&cell);
				VariantClear(&direct);
			}
		}
		VariantClear(&array);
	}

	TEST_METHOD(CurrentSelectedOutputUserNumberSwitchesView)
	{
		session.LoadDatabase();
		Assert::AreEqual(0L, session.RunMultiSelectedOutput());

		AssertSucceededHr(session.Obj()->put_CurrentSelectedOutputUserNumber(1));
		LONG cols1 = 0;
		AssertSucceededHr(session.Obj()->get_ColumnCount(&cols1));

		AssertSucceededHr(session.Obj()->put_CurrentSelectedOutputUserNumber(2));
		LONG cols2 = 0;
		LONG rows2 = 0;
		AssertSucceededHr(session.Obj()->get_ColumnCount(&cols2));
		AssertSucceededHr(session.Obj()->get_RowCount(&rows2));
		Assert::IsTrue(cols1 > 0);
		Assert::IsTrue(cols2 > 0);
		Assert::IsTrue(rows2 > 0);

		AssertSucceededHr(session.Obj()->put_CurrentSelectedOutputUserNumber(1));
		VARIANT header1;
		VariantInit(&header1);
		AssertSucceededHr(session.Obj()->GetSelectedOutputValue(0, cols1 - 1, &header1));
		std::wstring lastHeader1 = VariantToString(header1);
		VariantClear(&header1);

		AssertSucceededHr(session.Obj()->put_CurrentSelectedOutputUserNumber(2));
		VARIANT header2;
		VariantInit(&header2);
		AssertSucceededHr(session.Obj()->GetSelectedOutputValue(0, cols2 - 1, &header2));
		std::wstring lastHeader2 = VariantToString(header2);
		VariantClear(&header2);

		Assert::AreNotEqual(lastHeader1.c_str(), lastHeader2.c_str());
	}

	TEST_METHOD(GetNthSelectedOutputUserNumberList)
	{
		session.LoadDatabase();
		Assert::AreEqual(0L, session.RunMultiSelectedOutput());

		VARIANT list;
		VariantInit(&list);
		AssertSucceededHr(session.Obj()->GetNthSelectedOutputUserNumberList(&list));
		Assert::AreEqual(static_cast<int>(VT_ARRAY | VT_VARIANT), static_cast<int>(list.vt));
		Assert::AreEqual(1u, SafeArrayGetDim(list.parray));

		LONG lower = 0, upper = -1;
		AssertSucceededHr(SafeArrayGetLBound(list.parray, 1, &lower));
		AssertSucceededHr(SafeArrayGetUBound(list.parray, 1, &upper));
		Assert::AreEqual(0L, lower);
		Assert::IsTrue(upper >= 1);

		bool saw1 = false;
		bool saw2 = false;
		for (LONG i = lower; i <= upper; ++i)
		{
			VARIANT item;
			VariantInit(&item);
			AssertSucceededHr(SafeArrayGetElement(list.parray, &i, &item));
			Assert::AreEqual(static_cast<int>(VT_I4), static_cast<int>(item.vt));
			if (item.lVal == 1) saw1 = true;
			if (item.lVal == 2) saw2 = true;
			VariantClear(&item);
		}
		Assert::IsTrue(saw1);
		Assert::IsTrue(saw2);
		VariantClear(&list);
	}

	TEST_METHOD(GetComponentListAfterRun)
	{
		session.LoadDatabase();
		Assert::AreEqual(0L, session.RunSelectedOutput());

		VARIANT list;
		VariantInit(&list);
		AssertSucceededHr(session.Obj()->GetComponentList(&list));
		Assert::AreEqual(static_cast<int>(VT_ARRAY | VT_VARIANT), static_cast<int>(list.vt));
		Assert::AreEqual(1u, SafeArrayGetDim(list.parray));

		LONG lower = 0, upper = -1;
		AssertSucceededHr(SafeArrayGetLBound(list.parray, 1, &lower));
		AssertSucceededHr(SafeArrayGetUBound(list.parray, 1, &upper));
		Assert::IsTrue(upper >= lower);

		bool sawNa = false;
		for (LONG i = lower; i <= upper; ++i)
		{
			VARIANT item;
			VariantInit(&item);
			AssertSucceededHr(SafeArrayGetElement(list.parray, &i, &item));
			Assert::AreEqual(static_cast<int>(VT_BSTR), static_cast<int>(item.vt));
			if (item.bstrVal && _wcsicmp(item.bstrVal, L"Na") == 0)
			{
				sawNa = true;
			}
			VariantClear(&item);
		}
		Assert::IsTrue(sawNa);
		VariantClear(&list);
	}

	TEST_METHOD(SelectedOutputGettersNullPointerReturnEPointer)
	{
		AssertHr(E_POINTER, session.Obj()->GetSelectedOutputArray(nullptr));
		AssertHr(E_POINTER, session.Obj()->GetSelectedOutputValue(0, 0, nullptr));
		AssertHr(E_POINTER, session.Obj()->GetNthSelectedOutputUserNumberList(nullptr));
		AssertHr(E_POINTER, session.Obj()->GetComponentList(nullptr));
	}
};
