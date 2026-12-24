#pragma once

#ifdef _KERNEL_MODE
#include <ntddk.h>
#include <ntdef.h>
#else
#include <Windows.h>
#include <type_traits>
#include <utility>
#endif

#include <Intrin.h>
#include <cstdint>

#define SPOOF_FUNC CallSpoofer::SpoofFunction spoof(_AddressOfReturnAddress());

#ifdef _KERNEL_MODE
#define SPOOF_CALL(ret_type, name) (CallSpoofer::SafeCall<ret_type, decltype(name)>(name))
#else
#define SPOOF_CALL(name) (CallSpoofer::SafeCall<decltype(name)>(name))
#endif

#define MAX_FUNC_BUFFERED 100
#define SHELLCODE_GENERATOR_SIZE 500

namespace CallSpoofer
{
#ifdef _KERNEL_MODE

    using uintptr_t = unsigned __int64;

    template<typename T>
    struct is_same { static constexpr bool value = false; };

    template<typename T>
    struct is_same<T, T> { static constexpr bool value = true; };

#else
    using namespace std;
#endif
}

namespace CallSpoofer
{
    class SpoofFunction
    {
    public:
        uintptr_t temp = 0;
        const uintptr_t xor_key = 0xff00ff00ff00ff00;
        void* ret_addr_in_stack = 0;

        SpoofFunction(void* addr) : ret_addr_in_stack(addr)
        {
            temp = *(uintptr_t*)ret_addr_in_stack;
            temp ^= xor_key;
            *(uintptr_t*)ret_addr_in_stack = 0;
        }

        ~SpoofFunction()
        {
            temp ^= xor_key;
            *(uintptr_t*)ret_addr_in_stack = temp;
        }
    };

#ifdef _KERNEL_MODE
    __forceinline PVOID LocateShellCode(PVOID func, size_t size = 500)
    {
        void* addr = ExAllocatePoolWithTag(NonPagedPool, size, 'pspf');
        if (!addr)
            return nullptr;

        return memcpy(addr, func, size);
    }
#else
    __forceinline PVOID LocateShellCode(PVOID func, size_t size = SHELLCODE_GENERATOR_SIZE)
    {
        void* addr = VirtualAlloc(NULL, size, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);
        if (!addr)
            return nullptr;

        return memcpy(addr, func, size);
    }
#endif

#ifdef _KERNEL_MODE

    template<typename RetType, typename Func, typename... Args>
    RetType __declspec(safebuffers)ShellCodeGenerator(Func f, Args... args)

#else

    template<typename Func, typename... Args>
    auto __declspec(safebuffers)ShellCodeGenerator(Func f, Args... args)

#endif
    {
        const uintptr_t xor_key = 0xff00ff00ff00ff00;

        void* ret_addr = _AddressOfReturnAddress();
        uintptr_t temp = *(uintptr_t*)ret_addr;

        temp ^= xor_key;
        *(uintptr_t*)ret_addr = 0;

#ifdef _KERNEL_MODE
        if constexpr (is_same<RetType, void>::value)
        {
            f(args...);
            temp ^= xor_key;
            *(uintptr_t*)ret_addr = temp;
        }
        else
        {
            RetType ret = f(args...);
            temp ^= xor_key;
            *(uintptr_t*)ret_addr = temp;
            return ret;
        }
#else
        using return_type = typename std::invoke_result<Func, Args...>::type;

        if constexpr (std::is_same<return_type, void>::value)
        {
            f(args...);
            temp ^= xor_key;
            *(uintptr_t*)ret_addr = temp;
        }
        else
        {
            return_type ret = f(args...);
            temp ^= xor_key;
            *(uintptr_t*)ret_addr = temp;
            return ret;
        }
#endif
    }

#ifdef _KERNEL_MODE
    template<typename RetType, typename Func>
#else
    template<typename Func>
#endif
    class SafeCall
    {
        Func funcPtr;

    public:
        SafeCall(Func f) : funcPtr(f) {}

        template<typename... Args>
        __forceinline decltype(auto) operator()(Args... args)
        {
            SPOOF_FUNC;

#ifdef _KERNEL_MODE
            using p_shell = decltype(&ShellCodeGenerator<RetType, Func, Args...>);
            p_shell self = &ShellCodeGenerator<RetType, Func, Args...>;
#else
            using p_shell = decltype(&ShellCodeGenerator<Func, Args...>);
            p_shell self = &ShellCodeGenerator<Func, Args...>;
#endif

            static p_shell orig[MAX_FUNC_BUFFERED] = {};
            static p_shell alloc[MAX_FUNC_BUFFERED] = {};
            static size_t count = 0;

            p_shell target = nullptr;

            for (size_t i = 0; i < count; i++)
            {
                if (orig[i] == self)
                {
                    target = alloc[i];
                    break;
                }
            }

            if (!target)
            {
                target = (p_shell)LocateShellCode((PVOID)self);
                orig[count] = self;
                alloc[count] = target;
                count++;
            }

            return target(funcPtr, args...);
        }
    };
}