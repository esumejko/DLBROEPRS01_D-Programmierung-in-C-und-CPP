#pragma once

#ifndef SERIAL_MANAGER_H
#define SERIAL_MANAGER_H

#include <stddef.h>
#include <string.h>

#ifdef __cplusplus
extern "C" {
#endif

#define SERIAL_MANAGER_BUFFER_SIZE 128

typedef enum
{
    SERIAL_MANAGER_READ_OK = 1,
    SERIAL_MANAGER_NO_MESSAGE = 0,
    SERIAL_MANAGER_MESSAGE_TOO_LONG = -1,
    SERIAL_MANAGER_DESTINATION_TOO_SMALL = -2

} SerialManagerReadStatus;

void serial_manager_init(unsigned long baudrate);

void serial_manager_update(void);

int serial_manager_message_available(void);

SerialManagerReadStatus serial_manager_read_message(char *destination, size_t destination_size);

int serial_manager_send_message(const char *message);

#ifdef __cplusplus
}
#endif

#endif
