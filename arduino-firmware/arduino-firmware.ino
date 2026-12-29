#include "SerialManager.h"
#include "CommandHandler.h"

// Plattformabhängige LED-Matrix Einbindung
#if defined(ARDUINO_UNOWIFIR4)
#include "Arduino_LED_Matrix.h"
ArduinoLEDMatrix matrix;
#define HAS_LED_MATRIX
#endif

// LED Matrix IU Logo
const uint32_t iu[] = {
    0x36c36,
    0xc36c36c3,
    0x6c37c000,
};

// Zustand für nicht-blockierendes Feedback (500 ms)
static bool feedbackActive = false;
static unsigned long feedbackStartMillis = 0;
static const unsigned long feedbackDuration = 500;

// Hilfsfunktion für visuelles Feedback (ohne delay)
static void show_feedback(bool success)
{
#ifdef HAS_LED_MATRIX
    matrix.loadFrame(success ? LEDMATRIX_LIKE : LEDMATRIX_DANGER);
    feedbackStartMillis = millis();
    feedbackActive = true;
#else
    (void)success;
#endif
}

// Setzt das Logo nach Ablauf von feedbackDuration wieder zurück
static void matrix_update(void)
{
#ifdef HAS_LED_MATRIX
    if (feedbackActive && (millis() - feedbackStartMillis >= feedbackDuration))
    {
        matrix.loadFrame(iu);
        feedbackActive = false;
    }
#endif
}

void setup(void)
{
    serial_manager_init(9600);

#ifdef HAS_LED_MATRIX
    matrix.begin();
    matrix.loadSequence(LEDMATRIX_ANIMATION_STARTUP);
    matrix.play(true);
    delay(4900);
    matrix.loadFrame(LEDMATRIX_HEART_SMALL);
    delay(500);
    matrix.loadFrame(LEDMATRIX_HEART_BIG);
    delay(500);
    matrix.loadFrame(LEDMATRIX_HEART_SMALL);
    delay(500);
    matrix.loadFrame(iu);
#endif
}

void loop(void)
{
    serial_manager_update();
    matrix_update();

    if (!serial_manager_message_available())
    {
        return;
    }

    char input [SERIAL_MANAGER_BUFFER_SIZE];
    char response [40];
    CommandResult result;

    SerialManagerReadStatus serial_status =serial_manager_read_message(input, sizeof(input));

    if (serial_status == SERIAL_MANAGER_READ_OK)
    {
        result = command_handler_process(input, response, sizeof(response));
    }
    else
    {
        result = command_handler_receive_error(serial_status, response, sizeof(response));
    }

    serial_manager_send_message(response);

    if (result != COMMAND_RESULT_PONG)
    {
        show_feedback (result == COMMAND_RESULT_OK);
    }
}