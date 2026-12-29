#include "SerialManager.h"
#include "SerialBridge.h"

static char receive_buffer[SERIAL_MANAGER_BUFFER_SIZE];
static size_t receive_index = 0;
static int message_ready = 0;
static int message_too_long = 0;
static int discard_until_newline = 0;

void serial_manager_init(unsigned long baudrate)
{
    receive_index = 0;
    message_ready = 0;
    message_too_long = 0;
    discard_until_newline = 0;

    receive_buffer[0] = '\0';

    serial_bridge_begin(baudrate);
}

//Update Puffer
void serial_manager_update(void)
{
    while (serial_bridge_available() > 0 && !message_ready)
    {
        int received_byte = serial_bridge_read();

        if (received_byte < 0)
        {
            break;
        }

        char received_char = (char)received_byte;

        if (received_char == '\r')
        {
            continue;
        }

        if (received_char == '\n')
        {
            receive_buffer[receive_index] = '\0';

            message_ready = 1;
            break;
        }

        if (discard_until_newline)
        {
            continue;
        }

        if (receive_index < SERIAL_MANAGER_BUFFER_SIZE - 1)
        {
            receive_buffer[receive_index++] = received_char;
        }
        else
        {
            message_too_long = 1;
            discard_until_newline = 1;
        }
    }
}

int serial_manager_message_available(void)
{
    return message_ready;
}

SerialManagerReadStatus serial_manager_read_message(char* destination, size_t destination_size)
{
    if (!message_ready)
    {
        return SERIAL_MANAGER_NO_MESSAGE;
    }

    if (message_too_long)
    {
        receive_index = 0;
        message_ready = 0;
        message_too_long = 0;
        discard_until_newline = 0;

        return SERIAL_MANAGER_MESSAGE_TOO_LONG;
    }

    if (destination == NULL || destination_size == 0)
    {
        return SERIAL_MANAGER_DESTINATION_TOO_SMALL;
    }

    size_t message_length = strlen(receive_buffer);

    if (message_length + 1 > destination_size)
    {
        return SERIAL_MANAGER_DESTINATION_TOO_SMALL;
    }

    memcpy(destination, receive_buffer, message_length + 1);

    receive_index = 0;
    message_ready = 0;
    receive_buffer[0] = '\0';

    return SERIAL_MANAGER_READ_OK;
}

int serial_manager_send_message(const char* message)
{
    if (message == NULL)
    {
        return 0;
    }

    size_t message_length = strlen(message);

    size_t bytes_written = serial_bridge_write(message, message_length);

    if (bytes_written != message_length)
    {
        return 0;
    }

    const char newline = '\n';

    bytes_written = serial_bridge_write(&newline, 1);

    return (bytes_written == 1);
}
