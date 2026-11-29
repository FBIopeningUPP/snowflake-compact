/* Compact Snowflake V3 (MCU-Only Charlieplexed), ATtiny406, factory 20 MHz / 16 = 1.25 MHz.
 * 30 LEDs Charlieplexed on 6 pins spread around QFN-20:
 *   L0=PC3, L1=PC0, L2=PB3, L3=PA7, L4=PA4, L5=PA2
 * PB1 button to GND (internal pull-up):
 *   Short press: cycle 6 effects (Twinkle, Radial Bloom, Comet Spin, Spiral, Dual-Helix, Avalanche)
 *   Hold ~0.75 s: deep sleep (press again to wake)
 */
#define F_CPU 1250000UL
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <avr/cpufunc.h>
#include <util/delay.h>
#include <stdbool.h>
#include <stdint.h>

#define PA_CP (PIN2_bm | PIN4_bm | PIN7_bm)
#define PB_CP (PIN3_bm)
#define PC_CP (PIN0_bm | PIN3_bm)
#define NUM_MODES 6

typedef struct {
    volatile PORT_t *port;
    uint8_t bm;
} cp_pin_t;

static const cp_pin_t cp_pins[6] = {
    {&PORTC, PIN3_bm}, /* L0 */
    {&PORTC, PIN0_bm}, /* L1 */
    {&PORTB, PIN3_bm}, /* L2 */
    {&PORTA, PIN7_bm}, /* L3 */
    {&PORTA, PIN4_bm}, /* L4 */
    {&PORTA, PIN2_bm}, /* L5 */
};

static volatile uint8_t tick, edge;
static uint8_t mode, hold, consumed, frames;
static uint16_t rng = 0xACE1;

ISR(RTC_PIT_vect) {
    RTC.PITINTFLAGS = RTC_PI_bm;
    tick = 1;
}

ISR(PORTB_PORT_vect) {
    PORTB.INTFLAGS = PIN1_bm;
    edge = 1;
}

static inline void all_leds_off(void) {
    PORTA.DIRCLR = PA_CP;
    PORTA.OUTCLR = PA_CP;
    PORTB.DIRCLR = PB_CP;
    PORTB.OUTCLR = PB_CP;
    PORTC.DIRCLR = PC_CP;
    PORTC.OUTCLR = PC_CP;
}

static void drive_led_on(uint8_t n) {
    if (n >= 30) return;
    uint8_t anode = n / 5;
    uint8_t rem = n % 5;
    uint8_t cathode = (rem < anode) ? rem : (rem + 1);

    all_leds_off();
    cp_pins[anode].port->OUTSET = cp_pins[anode].bm;
    cp_pins[anode].port->DIRSET = cp_pins[anode].bm;
    cp_pins[cathode].port->DIRSET = cp_pins[cathode].bm;
}

static void flash_led(uint8_t n, uint8_t ms) {
    drive_led_on(n);
    while (ms--) _delay_ms(1);
    all_leds_off();
}

/* Rapidly multiplex a bitmask of up to 30 LEDs so multiple LEDs appear lit simultaneously. */
static void mux_mask(uint32_t mask, uint8_t passes) {
    for (uint8_t p = 0; p < passes; p++) {
        for (uint8_t i = 0; i < 30; i++) {
            if (mask & (1UL << i)) {
                drive_led_on(i);
                _delay_us(220);
            }
        }
    }
    all_leds_off();
}

static uint32_t ring_mask(uint8_t pos_in_arm) {
    uint32_t m = 0;
    for (uint8_t arm = 0; arm < 6; arm++) {
        m |= (1UL << (arm * 5 + pos_in_arm));
    }
    return m;
}

static uint32_t arm_mask(uint8_t arm) {
    return 0x1FUL << ((arm % 6) * 5);
}

static void pit(uint8_t on) {
    while (RTC.PITSTATUS & RTC_CTRLBUSY_bm) {}
    RTC.PITCTRLA = on ? (RTC_PERIOD_CYC16_gc | RTC_PITEN_bm) : 0;
    RTC.PITINTFLAGS = RTC_PI_bm;
}

static void nap(void) {
    cli();
    if (!tick && !edge) {
        sleep_enable();
        sei();
        sleep_cpu();
        sleep_disable();
    } else {
        sei();
    }
}

static uint16_t vdd_mv(void) {
    VREF.CTRLA = VREF_ADC0REFSEL_1V1_gc;
    ADC0.CTRLC = ADC_PRESC_DIV8_gc | ADC_REFSEL_VDDREF_gc;
    ADC0.MUXPOS = ADC_MUXPOS_INTREF_gc;
    ADC0.CTRLA = ADC_ENABLE_bm;
    _delay_us(100);
    ADC0.COMMAND = ADC_STCONV_bm;
    while (!(ADC0.INTFLAGS & ADC_RESRDY_bm)) {}
    uint16_t result = ADC0.RES;
    ADC0.INTFLAGS = ADC_RESRDY_bm;
    ADC0.CTRLA = 0;
    return result ? (uint16_t)(1125300UL / result) : 0;
}

static void deep_sleep(void) {
    all_leds_off();
    pit(0);
    tick = 0;
    edge = 0;
    PORTB.INTFLAGS = PIN1_bm;
    while (!(PORTB.IN & PIN1_bm)) {
        edge = 0;
        nap();
    }
    while (PORTB.IN & PIN1_bm) {
        edge = 0;
        nap();
    }
    hold = 0;
    consumed = 1;
    frames = 0;
    pit(1);
    tick = 0;
}

static uint8_t next_rand(void) {
    rng ^= rng << 7;
    rng ^= rng >> 9;
    rng ^= rng << 8;
    return (uint8_t)(rng % 30);
}

int main(void) {
    _PROTECTED_WRITE(CLKCTRL.MCLKCTRLB, CLKCTRL_PDIV_16X_gc | CLKCTRL_PEN_bm);
    all_leds_off();

    for (uint8_t i = 0; i < 8; i++) {
        (&PORTA.PIN0CTRL)[i] = PORT_ISC_INPUT_DISABLE_gc;
    }
    PORTB.PIN1CTRL = PORT_PULLUPEN_bm | PORT_ISC_BOTHEDGES_gc;

    RTC.CLKSEL = RTC_CLKSEL_INT1K_gc;
    while (RTC.PITSTATUS & RTC_CTRLBUSY_bm) {}
    RTC.PITINTCTRL = RTC_PI_bm;
    pit(1);

    set_sleep_mode(SLEEP_MODE_PWR_DOWN);
    sei();

    uint8_t step = 0;
    for (;;) {
        nap();
        if (tick) {
            tick = 0;
            bool pressed = !(PORTB.IN & PIN1_bm);
            if (pressed) {
                if (!consumed && ++hold >= 48) { /* ~0.75 s hold -> sleep */
                    deep_sleep();
                    continue;
                }
            } else {
                if (hold > 0 && !consumed) {
                    mode = (mode + 1) % NUM_MODES;
                    step = 0;
                    /* Quick radial confirmation flash */
                    mux_mask(ring_mask(0), 2);
                }
                hold = 0;
                consumed = 0;
            }

            if ((++frames & 0x01) == 0) { /* ~32 Hz animation tick */
                if ((frames & 0x7F) == 0 && vdd_mv() < 2650) {
                    deep_sleep();
                    continue;
                }
                switch (mode) {
                    case 0: { /* Mode 0: Multi-dot Twinkle & Shimmer */
                        uint32_t m = (1UL << next_rand()) | (1UL << next_rand()) | (1UL << next_rand());
                        mux_mask(m, 3);
                        break;
                    }
                    case 1: { /* Mode 1: Radial Snowflake Bloom (Inner -> Mid -> Branches -> Tips) */
                        static const uint8_t seq[4] = {0, 1, 3, 2};
                        uint8_t pos = seq[(step >> 1) & 3];
                        uint32_t m = ring_mask(pos);
                        if (pos == 3) m |= ring_mask(4); /* both side branches together */
                        mux_mask(m, 2);
                        step++;
                        break;
                    }
                    case 2: { /* Mode 2: Comet Spin (Full Arm Sweep) */
                        uint8_t arm = (step >> 1) % 6;
                        mux_mask(arm_mask(arm), 3);
                        step++;
                        break;
                    }
                    case 3: { /* Mode 3: Swirling Spiral (Arm + Radial Walk) */
                        uint8_t arm = step % 6;
                        uint8_t pos = (step / 6) % 5;
                        flash_led((uint8_t)(arm * 5 + pos), 4);
                        step = (step + 1) % 30;
                        break;
                    }
                    case 4: { /* Mode 4: Dual-Helix Opposite Arms */
                        uint8_t arm = (step >> 1) % 3;
                        mux_mask(arm_mask(arm) | arm_mask(arm + 3), 2);
                        step++;
                        break;
                    }
                    default: { /* Mode 5: Crazy Crystal Avalanche */
                        uint8_t phase = step & 7;
                        if (phase < 4) {
                            mux_mask(ring_mask(0) | ring_mask(2), 2);
                        } else if (phase < 6) {
                            mux_mask(ring_mask(3) | ring_mask(4), 2);
                        } else {
                            flash_led(next_rand(), 3);
                            flash_led(next_rand(), 3);
                        }
                        step++;
                        break;
                    }
                }
            }
        }
    }
}
