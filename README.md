# Lesson 2.4: hardware interrupts and debounce

Beetroot Academy, lesson 2.4 homework. A button interrupt on an STM32 with STM32CubeIDE and HAL, in C.

**Board.** The lesson names an STM32F401 Black Pill. My board is the WeAct Black Pill with an **STM32F411CEU6**, so the project is made for the F411. The KEY button (PA0) and the LED (PC13) are on the same pins.

## What the program does

- The KEY button on PA0 connects the pin to ground. PA0 is an external interrupt (EXTI line 0) with the internal pull-up and a falling-edge trigger. The line is enabled in the NVIC.
- `HAL_GPIO_EXTI_Callback()` checks that the interrupt came from pin 0 and sets a `volatile` flag. It does no other work.
- In `while (1)`, when the flag is set, the program toggles the LED on PC13 and adds 1 to the press counter `press_count`.
- Debounce, the method from the lesson: the callback disables the EXTI0 interrupt with `HAL_NVIC_DisableIRQ(EXTI0_IRQn)`. The main loop enables it again after PA0 has read "released" for 50 ms without a change. Before it enables the interrupt, it clears the pending bit of the EXTI line and then the pending state in the NVIC.

`#define DEBOUNCE_ENABLE` in `main.c` switches the debounce on (1) or off (0), so both measurements come from the same project.

## Files

| Path | Content |
|---|---|
| `firmware/firmware.ioc` | STM32CubeMX configuration |
| `firmware/Core/Src/main.c` | the program |
| `screenshots/` | PA0 GPIO settings and the NVIC tab |
| `captures/` | logic-analyzer capture of PA0 without debounce (`.sr`, opens in PulseView), the edge list and the picture below |

## Configuration

PA0, GPIO settings:

![PA0 GPIO settings](screenshots/pa0-gpio.png)

NVIC tab:

![NVIC tab](screenshots/nvic.png)

## Verification: 20 presses

The counter `press_count` was read in Live Expressions of STM32CubeIDE while the program ran. Each run is 20 presses at a normal pace. Measured on 2026-12-11.

| Run | Without debounce | With debounce |
|---|---|---|
| 1 | 25 | 20 |
| 2 | 23 | 20 |
| 3 | 26 | 20 |

More checks with debounce:

| Check | Counted |
|---|---|
| One press held for about 5 seconds | 1 |
| 5 presses as fast as possible | 5 |

### Where the extra counts come from

I recorded PA0 with a logic analyzer at 1 MHz without debounce: 15 presses gave 52 edges, 26 of them falling (15 would be clean). Most of the extra falling edges are at the **release**: the contact opens, touches again and opens again, so the signal goes up, down, up. The "down" in the middle is a falling edge, and the program counts it as a press. The longest bounce in the capture is 7.645 ms.

![PA0 at a clean release and at a bouncing release](captures/pa0-release-bounce.svg)

The 50 ms of the debounce is about 6.5 times the longest bounce I saw.

## Why the falling-edge trigger for the button on PA0

The button connects PA0 to ground, and the board has no pull-up on that pin, so the internal pull-up holds PA0 high while the button is released. A press takes PA0 from 3.3 V to about 0 V. That is a falling edge, so the falling-edge trigger makes the program react once, at the moment of the press.

- With the rising-edge trigger the program would count the release instead of the press.
- With both edges it would count the press and the release: two counts for one press, and the LED would toggle twice.
- Without the pull-up the released pin would float, and the counter would not be reliable.

## What I learned about this debounce

- Disabling an interrupt in the NVIC does not make it deaf. A bounce edge that arrives while EXTI0 is disabled is remembered in two places: the pending bit of the EXTI line and the pending state in the NVIC. If the program only enabled the interrupt again, the handler would run at once and count a press that did not happen. So both are cleared first: `__HAL_GPIO_EXTI_CLEAR_IT(GPIO_PIN_0)`, then `HAL_NVIC_ClearPendingIRQ(EXTI0_IRQn)`.
- The wait is for 50 ms of stable "released", not for 50 ms after the press. With a wait after the press only, a long hold would count twice, because the interrupt would listen again before the release bounce.
- The cost: a press that begins within 50 ms after a release can be skipped. My fastest pressing did not reach that limit.
