/* R3000 integer division on x86, the counterpart of crash_win32.c's
 * port_division_handler: a faulting div/idiv in the executable gets the MIPS
 * quotient (EAX) and remainder (EDX). SIGFPE does not tell a zero divisor
 * from INT_MIN / -1, so the divisor operand is read back. */
#include <signal.h>
#include <stdint.h>
#include <string.h>
#include <ucontext.h>

extern const unsigned char __executable_start[], etext[];

static uint32_t reg(const greg_t *g, int r)
{
    static const int map[8] = {REG_EAX, REG_ECX, REG_EDX, REG_EBX, REG_ESP, REG_EBP, REG_ESI, REG_EDI};
    return (uint32_t)g[map[r]];
}

/* Reads a 32-bit ModRM operand and returns its encoded length. */
static int read_operand(const unsigned char *p, const greg_t *g, uint32_t *value)
{
    int mod = p[0] >> 6, rm = p[0] & 7, length = 1, disp = (mod == 1) ? 1 : (mod == 2) ? 4 : 0;
    uint32_t address = 0;
    int32_t offset = 0;

    if (mod == 3)
    {
        *value = reg(g, rm);
        return 1;
    }
    if (rm == 4)
    {
        int index = (p[1] >> 3) & 7;
        address = (index != 4) ? reg(g, index) << (p[1] >> 6) : 0;
        rm = p[1] & 7;
        length = 2;
    }
    if (rm == 5 && mod == 0)
    {
        disp = 4;
    }
    else
    {
        address += reg(g, rm);
    }
    if (disp == 1)
    {
        offset = (int8_t)p[length];
    }
    else if (disp == 4)
    {
        memcpy(&offset, p + length, 4);
    }
    memcpy(value, (const void *)(uintptr_t)(address + (uint32_t)offset), 4);
    return length + disp;
}

static void on_divide_fault(int signal_number, siginfo_t *info, void *context)
{
    greg_t *g = ((ucontext_t *)context)->uc_mcontext.gregs;
    const unsigned char *ip = (const unsigned char *)(uintptr_t)g[REG_EIP];
    uint32_t dividend = (uint32_t)g[REG_EAX], divisor;

    (void)info;
    if (ip >= __executable_start && ip < etext && ip[0] == 0xF7 && ((ip[1] >> 3) & 6) == 6)
    {
        int is_signed = (ip[1] >> 3) & 1;
        int length = 1 + read_operand(ip + 1, g, &divisor);

        if (divisor == 0 || (is_signed && divisor == UINT32_MAX && dividend == 0x80000000u))
        {
            g[REG_EAX] = divisor ? (greg_t)dividend : (is_signed && (int32_t)dividend < 0) ? 1 : -1;
            g[REG_EDX] = divisor ? 0 : (greg_t)dividend;
            g[REG_EIP] += length;
            return;
        }
    }
    signal(signal_number, SIG_DFL);
}

void port_install_crash_handler(void)
{
    struct sigaction action = {.sa_sigaction = on_divide_fault, .sa_flags = SA_SIGINFO};
    sigaction(SIGFPE, &action, NULL);
}

void port_watchdog_kick(void)
{
}
