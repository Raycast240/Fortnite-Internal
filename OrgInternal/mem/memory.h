#pragma once
#include <Windows.h>
#include <intrin.h>

inline bool valid_pointer(uintptr_t address)
{
	return (address > 0x10000 && address < 0x00007FFFFFFEFFFFULL);
}

template<typename ReadT>
ReadT read(DWORD_PTR address, const ReadT& def = ReadT())
{
    if (valid_pointer(address)) {
        __try {
            return *(ReadT*)(address);
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }

    return def;
}

template<typename WriteT>
void write(DWORD_PTR address, WriteT value)
{
    if (valid_pointer(address)) {
        __try {
            *(WriteT*)(address) = value;
        }
        __except (EXCEPTION_EXECUTE_HANDLER) {}
    }
}
