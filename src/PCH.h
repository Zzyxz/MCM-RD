#pragma once

#include "F4SE/F4SE.h"
#include "RE/Fallout.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>

#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <variant>
#include <vector>

#include <fmt/printf.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <spdlog/sinks/msvc_sink.h>

using UInt8 = std::uint8_t;
using UInt16 = std::uint16_t;
using UInt32 = std::uint32_t;
using UInt64 = std::uint64_t;
using SInt32 = std::int32_t;

using BSFixedString = RE::BSFixedString;
using BSFixedStringW = RE::BSFixedStringWCS;
using ButtonEvent = RE::ButtonEvent;
using GFxMovieRoot = RE::Scaleform::GFx::ASMovieRootBase;
using GFxMovieView = RE::Scaleform::GFx::Movie;
using GFxValue = RE::Scaleform::GFx::Value;
using IMenu = RE::IMenu;
using TESDescription = RE::TESDescription;
using TESForm = RE::TESForm;
using TESFullName = RE::TESFullName;
using TESGlobal = RE::TESGlobal;
using BGSListForm = RE::BGSListForm;

namespace LegacyLog
{
	template <class... Args>
	void Info(const char* a_format, Args&&... a_args)
	{
		F4SE::log::info("{}", fmt::sprintf(a_format, std::forward<Args>(a_args)...));
	}

	template <class... Args>
	void Warn(const char* a_format, Args&&... a_args)
	{
		F4SE::log::warn("{}", fmt::sprintf(a_format, std::forward<Args>(a_args)...));
	}
}

#define _MESSAGE(...) LegacyLog::Info(__VA_ARGS__)
#define _DMESSAGE(...) LegacyLog::Info(__VA_ARGS__)
#define _WARNING(...) LegacyLog::Warn(__VA_ARGS__)
#define ASSERT(x) assert(x)
#define STATIC_ASSERT(x) static_assert(x)
#define DLLEXPORT __declspec(dllexport)

template <class T>
class SafeDataHolder
{
public:
	void Lock() { _lock.lock(); }
	void Release() { _lock.unlock(); }

	T m_data;

private:
	std::recursive_mutex _lock;
};

class GFxFunctionHandler : public RE::Scaleform::GFx::FunctionHandler
{
public:
	struct Args
	{
		GFxValue* result;
		GFxMovieRoot* movie;
		GFxValue* args;
		UInt32 numArgs;
	};

	virtual void Invoke(Args* a_args) = 0;

	void Call(const Params& a_params) override
	{
		Args args{ a_params.retVal, a_params.movie->asMovieRoot.get(), a_params.args, a_params.argCount };
		Invoke(&args);
	}
};

template <class T>
void RegisterFunction(GFxValue* a_object, GFxMovieRoot* a_movie, const char* a_name)
{
	GFxValue function;
	a_movie->CreateFunction(&function, new T());
	a_object->SetMember(a_name, function);
}
