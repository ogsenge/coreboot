/* SPDX-License-Identifier: GPL-2.0-or-later */

#include <bootstate.h>
#include <stddef.h>
#include <superio/nuvoton/common/hwm.h>

/* HWM base address, set in devicetree.cb (pnp 2e.b, io 0x60 = 0x290). */
#define HWM_IOBASE		0x290

/* Per-fan register bank: CPUFAN is bank 2 on this board (pwm2/fan2). */
#define BANK_CPUFAN		2

/*
 * Quiet SmartFan IV curve for the CPU fan, keyed off SYSTIN (temp1).
 * CPUTIN is not wired on this board and floats, so SYSTIN is used as the
 * source. Values match the curve verified under Linux via the nct6775
 * driver (pwm2_auto_point*): 32/40/48/56 C -> 70/100/140/195 PWM,
 * full speed from 63 C.
 */
static const struct nuvoton_fan_curve fans[] = {
	{
		.name			= "CPUFAN",
		.bank			= BANK_CPUFAN,
		.source			= NUVOTON_FAN_SOURCE_SYSTIN,
		.temp			= { 32, 40, 48, 56 },
		.duty			= { 70, 100, 140, 195 },
		.temp_tolerance		= 2,
		.step_up_time		= 10,	/* 1.0 s per step */
		.step_down_time		= 30,	/* 3.0 s per step */
		.duty_per_step_up	= 8,
		.duty_per_step_down	= 4,
		.crit_temp		= 63,
		.crit_duty_en		= 1,
		.crit_duty		= 255,
		.crit_temp_tolerance	= 2,
	},
};

static void hwm_init(void *arg)
{
	for (size_t i = 0; i < ARRAY_SIZE(fans); i++)
		nuvoton_hwm_configure_fan(HWM_IOBASE, &fans[i]);
}

BOOT_STATE_INIT_ENTRY(BS_POST_DEVICE, BS_ON_EXIT, hwm_init, NULL);
