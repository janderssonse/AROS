/* Copyright (C) 2026, The AROS Development Team. All rights reserved.
 *
 * A single edge must service all pending causes in UART priority order.
 * Reading IIR acknowledges THRI, so also check that it was dispatched.
 */
#include <assert.h>
#include <stddef.h>
#include <hardware/uart.h>

typedef unsigned char UBYTE;
typedef unsigned int ULONG;
struct HIDDSerialUnitData {
    int unused;
};
struct class_static_data {
    struct HIDDSerialUnitData *units[1];
};
#define AROS_UFCA(t, v, r) v
#define AROS_UFC3(t, f, a, b, c) f(a, b, c)
#define SysBase NULL

enum { LINE = 1, RX = 2, TX = 4, MODEM = 8 };
static int pending, reads, served, stuck;
static int receive_id = UART_IIR_RDI;

static int serial_inp(struct HIDDSerialUnitData *unit, int reg)
{
    assert(unit);
    if (reg == UART_LSR) {
        pending &= ~LINE;
        served |= LINE;
        return 0;
    }
    if (reg == UART_MSR) {
        pending &= ~MODEM;
        served |= MODEM;
        return 0;
    }
    assert(reg == UART_IIR);
    reads++;
    assert(reads <= 16);
    if (stuck || (pending & LINE)) {
        return UART_IIR_RLSI;
    }
    if (pending & RX) {
        return receive_id;
    }
    if (pending & TX) {
        pending &= ~TX;
        return UART_IIR_THRI;
    }
    return pending & MODEM ? UART_IIR_MSI : UART_IIR_NO_INT;
}

static void serialunit_receive_data(void *unit, void *unused, void *base)
{
    pending &= ~RX;
    served |= RX;
}

static ULONG serialunit_write_more_data(void *unit, void *unused, void *base)
{
    served |= TX;
    return 0;
}

#include "handler.inc"

int main(void)
{
    struct HIDDSerialUnitData unit = {0};
    struct class_static_data data = {{NULL}};

    common_serial_int_handler(&data, 0);
    assert(!reads);
    data.units[0] = &unit;
    for (int mask = 0; mask < 16; mask++) {
        served = reads = 0;
        pending = mask;
        common_serial_int_handler(&data, 0);
        assert(!pending && served == mask);
    }
    /* A FIFO receive timeout has the same interrupt ID as received data. */
    receive_id = 0x0c;
    served = reads = 0;
    pending = RX | TX;
    common_serial_int_handler(&data, 0);
    assert(!pending && served == (RX | TX));

    reads = 0;
    stuck = 1;
    common_serial_int_handler(&data, 0);
    assert(reads == 16);
    return 0;
}
