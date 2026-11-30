// =====================================================================================
//  boards/esp32-nodemcu-oled096/interface.cpp
//  ESP32-WROOM-32 NodeMCU + 0.96" SH1106 I2C OLED + CC1101 + NRF24 + IR TX + 4 buttons
//  (Up/Down/Left/Right only -- Right: tap=Next, double-tap=Select, long-press=Back)
// =====================================================================================

#include "core/powerSave.h"
#include <globals.h>
#include <interface.h>

#include "hal/device.h"

// -------------------------------------------------------------------------------------
//  Button wiring -- all to GND, internal pull-ups, no 5th Sel button.
// -------------------------------------------------------------------------------------
#define BTN_UP 27
#define BTN_DOWN 26
#define BTN_LEFT 25  // Prev
#define BTN_RIGHT 14 // Next / double-tap = Sel / long-press = Esc

namespace {
constexpr unsigned long kDebounceMs = 60;
constexpr unsigned long kDoublePressWindowMs = 350;
constexpr unsigned long kLongPressMs = 700;

bool rightWasDown = false;
unsigned long rightDownAt = 0;
unsigned long lastRightReleaseAt = 0;
bool rightPendingSingle = false;
unsigned long rightPendingSince = 0;
bool rightLongFired = false;

inline bool rawPressed(int pin) { return digitalRead(pin) == LOW; }
} // namespace

/***************************************************************************************
** Function name: _setup_gpio()
***************************************************************************************/
void _setup_gpio() {
    // -- I2C bus: drives the OLED (TFT_SDA/TFT_SCL build flags) and the user-facing
    // Grove/I2C bus.
    bruceConfigPins.i2c_bus = {(gpio_num_t)21, (gpio_num_t)22}; // sda, scl

    // -- Shared VSPI bus: CC1101 and NRF24 share SCK/MISO/MOSI, each with its own CS.
    bruceConfigPins.CC1101_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)5, (gpio_num_t)4
    }; // sck, miso, mosi, cs, gdo0
    bruceConfigPins.NRF24_bus = {
        (gpio_num_t)18, (gpio_num_t)19, (gpio_num_t)23, (gpio_num_t)15, (gpio_num_t)2
    }; // sck, miso, mosi, cs, io0(=CE)

    // -- IR TX only (3-pin pre-driven IR module: VCC/GND/SIG). No RX wired, so irRx
    // stays at its firmware default (-1 / disabled) -- IR Read just won't find a pin,
    // everything else (TV-B-Gone, Projector-B-Gone, Custom IR send) still works.
    bruceConfigPins.irTx = 32;

    bruceConfigPins.rfModule = CC1101_SPI_MODULE;

    // Park both chip-selects HIGH (deselected) and CE LOW before anything else touches
    // the shared SPI bus.
    pinMode(bruceConfigPins.CC1101_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.CC1101_bus.cs, HIGH);
    pinMode(bruceConfigPins.NRF24_bus.cs, OUTPUT);
    digitalWrite(bruceConfigPins.NRF24_bus.cs, HIGH);
    pinMode(bruceConfigPins.NRF24_bus.io0, OUTPUT);
    digitalWrite(bruceConfigPins.NRF24_bus.io0, LOW);

    pinMode(BTN_UP, INPUT_PULLUP);
    pinMode(BTN_DOWN, INPUT_PULLUP);
    pinMode(BTN_LEFT, INPUT_PULLUP);
    pinMode(BTN_RIGHT, INPUT_PULLUP);
}

/*********************************************************************
** Function: InputHandler
** 4 physical buttons. Up/Down/Left are plain single presses. Right is
** overloaded: tap = Next, double-tap (within 350ms) = Select,
** hold 700ms+ = Back/Esc.
**********************************************************************/
void InputHandler(void) {
    static unsigned long lastPoll = 0;
    if (millis() - lastPoll < kDebounceMs && !LongPress) return;

    bool up = rawPressed(BTN_UP);
    bool down = rawPressed(BTN_DOWN);
    bool left = rawPressed(BTN_LEFT);
    bool right = rawPressed(BTN_RIGHT);

    // --- resolve any pending single-Next press whose double-tap window expired ---
    if (rightPendingSingle && millis() - rightPendingSince > kDoublePressWindowMs) {
        NextPress = true;
        rightPendingSingle = false;
        lastPoll = millis();
    }

    if (up || down || left || right) {
        if (!wakeUpScreen()) AnyKeyPress = true;
        else return;
        lastPoll = millis();
    } else {
        return;
    }

    if (up) UpPress = true;
    if (down) DownPress = true;
    if (left) PrevPress = true;

    // --- Right button: edge-triggered double-tap / long-press state machine ---
    if (right && !rightWasDown) {
        rightWasDown = true;
        rightDownAt = millis();
        rightLongFired = false;
    }

    if (right && rightWasDown) {
        if (!rightLongFired && millis() - rightDownAt >= kLongPressMs) {
            EscPress = true;
            LongPress = true;
            rightLongFired = true;
            rightPendingSingle = false; // a long-press cancels any pending tap
        }
        return; // still held, wait for release before counting it as a tap
    }

    if (!right && rightWasDown) {
        rightWasDown = false;
        LongPress = false;
        if (rightLongFired) return; // already handled as Esc on the hold

        if (rightPendingSingle && millis() - rightPendingSince <= kDoublePressWindowMs) {
            SelPress = true; // this is the 2nd tap -> Select
            rightPendingSingle = false;
        } else {
            rightPendingSingle = true; // 1st tap -> wait to see if a 2nd one follows
            rightPendingSince = millis();
        }
    }
}
