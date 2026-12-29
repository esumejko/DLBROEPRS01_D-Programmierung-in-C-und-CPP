#pragma once

#ifndef SERIAL_BRIDGE_H
#define SERIAL_BRIDGE_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void serial_bridge_begin(unsigned long baudrate);

int serial_bridge_available(void);

int serial_bridge_read(void);

size_t serial_bridge_write(const char *data, size_t length);

#ifdef __cplusplus
}
#endif

#endif
