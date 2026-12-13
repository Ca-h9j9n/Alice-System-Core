/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <windows.h>
#include <stdbool.h>
#define LIBCO_C
#include <libco.h>

static thread_local bool converted_thread;

cothread_t co_active(void)
{
    if (IsThreadAFiber())
        return GetCurrentFiber();

    cothread_t fiber = ConvertThreadToFiber(NULL);
    converted_thread = fiber != NULL;
    return fiber;
}

static VOID WINAPI fiber_entry(LPVOID argument)
{
    void (*entry)(void) = (void (*)(void))argument;
    entry();
}

cothread_t co_create(unsigned int size, void (*entry)(void))
{
    return CreateFiberEx(0, size, FIBER_FLAG_FLOAT_SWITCH, fiber_entry, (LPVOID)entry);
}

void co_delete(cothread_t fiber)
{
    DeleteFiber(fiber);
}

void co_switch(cothread_t fiber)
{
    SwitchToFiber(fiber);
}

void xs35_release_windows_fiber(void)
{
    if (converted_thread && ConvertFiberToThread())
        converted_thread = false;
}
