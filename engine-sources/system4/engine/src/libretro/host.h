// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <stdbool.h>

int xsys4_run_game(int argc, char **argv);
void xsys4_yield(void);
void xsys4_vm_step(void);
void xsys4_capture(unsigned width, unsigned height);
void xsys4_mix(float *samples, unsigned frames);
void xsys4_mouse_get(int *x, int *y);
void xsys4_mouse_set(int x, int y);
void xsys4_mouse_show(bool show);
bool xsys4_reset_requested(void);
const char *xsys4_system_resource(const char *name, char *path, unsigned capacity);
void xsys4_report_error(const char *message);

#ifdef XSYS4_RGB30_HW
bool xsys4_hardware_video(void);
bool xsys4_hardware_cursor(int *x, int *y);
void xsys4_hardware_frame(unsigned width, unsigned height);
void gfx_present_hardware(unsigned framebuffer);
#endif
