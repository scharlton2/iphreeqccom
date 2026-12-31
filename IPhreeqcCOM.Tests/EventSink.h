#pragma once

#include <windows.h>
#include <ole2.h>
#include <string>

#include "IPhreeqcCOM.h"

class CallbackSink : public IDispatch
{
public:
	CallbackSink()
		: refs_(1)
		, returnType_(VT_R8)
		, returnDouble_(2012.0)
		, fireCount_(0)
	{
	}

	void SetReturn(VARTYPE vt, double value)
	{
		returnType_ = vt;
		returnDouble_ = value;
	}

	int FireCount() const { return fireCount_; }
	const std::wstring& LastString() const { return lastString_; }
	double LastX1() const { return lastX1_; }
	double LastX2() const { return lastX2_; }

	HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) override
	{
		if (!ppv)
		{
			return E_POINTER;
		}
		if (riid == IID_IUnknown || riid == IID_IDispatch || riid == DIID__IPhreeqcEvents)
		{
			*ppv = static_cast<IDispatch*>(this);
			AddRef();
			return S_OK;
		}
		*ppv = nullptr;
		return E_NOINTERFACE;
	}

	ULONG STDMETHODCALLTYPE AddRef() override
	{
		return ++refs_;
	}

	ULONG STDMETHODCALLTYPE Release() override
	{
		ULONG refs = --refs_;
		if (refs == 0)
		{
			delete this;
		}
		return refs;
	}

	HRESULT STDMETHODCALLTYPE GetTypeInfoCount(UINT* pctinfo) override
	{
		if (!pctinfo)
		{
			return E_POINTER;
		}
		*pctinfo = 0;
		return S_OK;
	}

	HRESULT STDMETHODCALLTYPE GetTypeInfo(UINT, LCID, ITypeInfo**) override
	{
		return E_NOTIMPL;
	}

	HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID, LPOLESTR* names, UINT count, LCID, DISPID* ids) override
	{
		if (!names || !ids || count == 0)
		{
			return E_INVALIDARG;
		}
		if (_wcsicmp(names[0], L"Callback") == 0)
		{
			ids[0] = 1;
			return S_OK;
		}
		return DISP_E_UNKNOWNNAME;
	}

	HRESULT STDMETHODCALLTYPE Invoke(
		DISPID dispIdMember,
		REFIID,
		LCID,
		WORD,
		DISPPARAMS* pDispParams,
		VARIANT*,
		EXCEPINFO*,
		UINT*) override
	{
		if (dispIdMember != 1)
		{
			return DISP_E_MEMBERNOTFOUND;
		}
		if (!pDispParams || pDispParams->cArgs < 4)
		{
			return DISP_E_BADPARAMCOUNT;
		}

		VARIANT* valueArg = nullptr;
		if (pDispParams->rgvarg[0].vt == (VT_VARIANT | VT_BYREF))
		{
			valueArg = pDispParams->rgvarg[0].pvarVal;
		}
		else if (pDispParams->rgvarg[0].vt == (VT_BYREF | VT_VARIANT))
		{
			valueArg = pDispParams->rgvarg[0].pvarVal;
		}
		if (!valueArg)
		{
			return DISP_E_TYPEMISMATCH;
		}

		lastX1_ = pDispParams->rgvarg[3].dblVal;
		lastX2_ = pDispParams->rgvarg[2].dblVal;
		if (pDispParams->rgvarg[1].vt == VT_BSTR && pDispParams->rgvarg[1].bstrVal)
		{
			lastString_ = pDispParams->rgvarg[1].bstrVal;
		}
		else
		{
			lastString_.clear();
		}
		++fireCount_;

		VariantClear(valueArg);
		switch (returnType_)
		{
		case VT_R8:
			valueArg->vt = VT_R8;
			valueArg->dblVal = returnDouble_;
			break;
		case VT_R4:
			valueArg->vt = VT_R4;
			valueArg->fltVal = static_cast<float>(returnDouble_);
			break;
		case VT_I2:
			valueArg->vt = VT_I2;
			valueArg->iVal = static_cast<SHORT>(returnDouble_);
			break;
		case VT_I4:
			valueArg->vt = VT_I4;
			valueArg->lVal = static_cast<LONG>(returnDouble_);
			break;
		case VT_I8:
			valueArg->vt = VT_I8;
			valueArg->llVal = static_cast<LONGLONG>(returnDouble_);
			break;
		default:
			valueArg->vt = returnType_;
			break;
		}
		return S_OK;
	}

private:
	ULONG refs_;
	VARTYPE returnType_;
	double returnDouble_;
	int fireCount_;
	double lastX1_;
	double lastX2_;
	std::wstring lastString_;
};

inline HRESULT AdviseCallback(IPhreeqcCOM* obj, CallbackSink* sink, DWORD* cookie)
{
	IConnectionPointContainer* container = nullptr;
	HRESULT hr = obj->QueryInterface(IID_IConnectionPointContainer, reinterpret_cast<void**>(&container));
	if (FAILED(hr))
	{
		return hr;
	}
	IConnectionPoint* point = nullptr;
	hr = container->FindConnectionPoint(DIID__IPhreeqcEvents, &point);
	container->Release();
	if (FAILED(hr))
	{
		return hr;
	}
	hr = point->Advise(sink, cookie);
	point->Release();
	return hr;
}

inline HRESULT UnadviseCallback(IPhreeqcCOM* obj, DWORD cookie)
{
	IConnectionPointContainer* container = nullptr;
	HRESULT hr = obj->QueryInterface(IID_IConnectionPointContainer, reinterpret_cast<void**>(&container));
	if (FAILED(hr))
	{
		return hr;
	}
	IConnectionPoint* point = nullptr;
	hr = container->FindConnectionPoint(DIID__IPhreeqcEvents, &point);
	container->Release();
	if (FAILED(hr))
	{
		return hr;
	}
	hr = point->Unadvise(cookie);
	point->Release();
	return hr;
}
