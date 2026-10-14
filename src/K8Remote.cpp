#include "K8Remote.h"

/*
 * IRremote 4.x configuration - these defines MUST appear before the
 * <IRremote.hpp> include.
 *
 *   DECODE_NEC            only decode the NEC protocol used by the K8 remote
 *   NO_LED_FEEDBACK_CODE  no feedback-LED code (we drive a WS2812 strip,
 *                         and the ESP8266 built-in LED is on GPIO2)
 */
#define DECODE_NEC
#define NO_LED_FEEDBACK_CODE
#include <IRremote.hpp>

void k8RemoteBegin() {
    // IRremote 4.x disables LED feedback by default, so begin(pin) is enough.
    // On ESP8266 the receiver is sampled from a Timer1 interrupt every 50 us.
    IrReceiver.begin(IR_RECEIVE_PIN);
    DBG_PRINT(F("[IR] receiver started on pin "));
    DBG_PRINTLN(IR_RECEIVE_PIN);
}

K8Signal k8RemotePoll() {
    if (!IrReceiver.decode()) {
        return SIG_NONE; // no new frame yet
    }

    const IRData& d = IrReceiver.decodedIRData;

    // Only accept complete (non-repeat) NEC frames.
    if (d.protocol != NEC || (d.flags & IRDATA_FLAGS_IS_REPEAT)) {
        IrReceiver.resume();
        return SIG_NONE;
    }

    const uint8_t command = (uint8_t)d.command;
    IrReceiver.resume(); // ready for the next frame before doing any work

    // Command 0x00 is the K8 remote's "in between" code - the Attiny firmware
    // ignores it, so we do too.
    if (command == SIG_NONE) {
        return SIG_NONE;
    }

#if SERIAL_DEBUG
    DBG_PRINT(F("[IR] NEC addr=0x"));
    DBG_PRINT(d.address, HEX);
    DBG_PRINT(F(" cmd=0x"));
    DBG_PRINT(command, HEX);
    DBG_PRINT(F(" ("));
    DBG_PRINT(k8SignalName((K8Signal)command));
    DBG_PRINTLN(F(")"));
#endif

    return (K8Signal)command;
}

const char* k8SignalName(K8Signal signal) {
    switch (signal) {
        case SIG_RED:        return "red";
        case SIG_GREEN:      return "green";
        case SIG_BLUE:       return "blue";
        case SIG_YELLOW:     return "yellow";
        case SIG_MAGENTA:    return "magenta";
        case SIG_CYAN:       return "cyan";
        case SIG_WHITE:      return "white";
        case SIG_FADE:       return "fade";
        case SIG_RGBSTROBE:  return "rgbstrobe";
        case SIG_STROBEPLUS: return "strobeplus";
        case SIG_RAINBOW:    return "rainbow";
        case SIG_HALFSTROBE: return "halfstrobe";
        case SIG_GRSTROBE:   return "grstrobe";
        case SIG_BGSTROBE:   return "bgstrobe";
        case SIG_DEMO:       return "demo";
        case SIG_NEXT:       return "next";
        case SIG_PREVIOUS:   return "previous";
        case SIG_ON:         return "on";
        case SIG_OFF:        return "off";
        case SIG_EXTRA1:     return "extra1";
        case SIG_EXTRA2:     return "extra2";
        case SIG_EXTRA3:     return "extra3";
        case SIG_EXTRA4:     return "extra4";
        case SIG_EXTRA5:     return "extra5";
        case SIG_NONE:
        default:             return "unknown";
    }
}