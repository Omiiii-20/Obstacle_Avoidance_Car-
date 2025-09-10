#include "ti_msp_dl_config.h"

/* Motor Pins */
#define MOTOR_1_PIN     (DL_GPIO_PIN_13)
#define MOTOR_1_IOMUX   (IOMUX_PINCM30)

#define MOTOR_2_PIN     (DL_GPIO_PIN_14)
#define MOTOR_2_IOMUX   (IOMUX_PINCM31)

#define MOTOR_3_PIN     (DL_GPIO_PIN_24)
#define MOTOR3_IOMUX    (IOMUX_PINCM52)

#define MOTOR_4_PIN     (DL_GPIO_PIN_23)
#define MOTOR4_IOMUX    (IOMUX_PINCM51)

#define MOTOR_PORT      (GPIOB)

/* IR Sensor Pins */
#define IR_SENSOR_LEFT_PIN     (DL_GPIO_PIN_5)
#define IR_SENSOR_LEFT_IOMUX   (IOMUX_PINCM18)
#define IR_SENSOR_LEFT_PORT    (GPIOB)

#define IR_SENSOR_RIGHT_PIN    (DL_GPIO_PIN_3)
#define IR_SENSOR_RIGHT_IOMUX  (IOMUX_PINCM16)
#define IR_SENSOR_RIGHT_PORT   (GPIOB)

/* Start/Stop Switch */
#define SWITCH_PIN       (DL_GPIO_PIN_2)
#define SWITCH_IOMUX     (IOMUX_PINCM15)
#define SWITCH_PORT      (GPIOB)

/* Delay */
void delay_ms(uint32_t ms) {
    for (volatile uint32_t i = 0; i < ms * 3000; i++);
}

/* Motor Controls */
void stopMotors(void) {
    DL_GPIO_clearPins(MOTOR_PORT, MOTOR_1_PIN | MOTOR_2_PIN | MOTOR_3_PIN | MOTOR_4_PIN);
}

void moveForward(void) {
    DL_GPIO_setPins(MOTOR_PORT, MOTOR_1_PIN | MOTOR_3_PIN);
    DL_GPIO_clearPins(MOTOR_PORT, MOTOR_2_PIN | MOTOR_4_PIN);
}

void turnLeft(void) {
    DL_GPIO_clearPins(MOTOR_PORT, MOTOR_1_PIN | MOTOR_2_PIN);
    DL_GPIO_setPins(MOTOR_PORT, MOTOR_3_PIN);
    DL_GPIO_clearPins(MOTOR_PORT, MOTOR_4_PIN);
}

void turnRight(void) {
    DL_GPIO_setPins(MOTOR_PORT, MOTOR_1_PIN);
    DL_GPIO_clearPins(MOTOR_PORT, MOTOR_2_PIN | MOTOR_3_PIN | MOTOR_4_PIN);
}

/* Debounce and toggle */
int readSwitchToggled(int *lastState) {
    int current = DL_GPIO_readPins(SWITCH_PORT, SWITCH_PIN);
    if (*lastState && !current) { // Falling edge
        delay_ms(50); // debounce delay
        if (!DL_GPIO_readPins(SWITCH_PORT, SWITCH_PIN)) {
            *lastState = 0;
            return 1;
        }
    } else if (!*lastState && current) {
        *lastState = 1;
    }
    return 0;
}

int main(void) {
    SYSCFG_DL_init();

    /* Motor Output Init */
    DL_GPIO_initDigitalOutput(MOTOR_1_IOMUX);
    DL_GPIO_initDigitalOutput(MOTOR_2_IOMUX);
    DL_GPIO_initDigitalOutput(MOTOR3_IOMUX);
    DL_GPIO_initDigitalOutput(MOTOR4_IOMUX);
    DL_GPIO_enableOutput(MOTOR_PORT, MOTOR_1_PIN | MOTOR_2_PIN | MOTOR_3_PIN | MOTOR_4_PIN);

    /* IR Sensor Init */
    DL_GPIO_initDigitalInput(IR_SENSOR_LEFT_IOMUX);
    DL_GPIO_initDigitalInput(IR_SENSOR_RIGHT_IOMUX);

    /* Switch Init */
    DL_GPIO_initDigitalInput(SWITCH_IOMUX);

    int isBotRunning = 0;
    int switchLastState = 1;

    while (1) {
        // Toggle state on switch press
        if (readSwitchToggled(&switchLastState)) {
            isBotRunning = !isBotRunning;
            stopMotors();
            delay_ms(300);
        }

        if (isBotRunning) {
            int left = DL_GPIO_readPins(IR_SENSOR_LEFT_PORT, IR_SENSOR_LEFT_PIN);
            int right = DL_GPIO_readPins(IR_SENSOR_RIGHT_PORT, IR_SENSOR_RIGHT_PIN);

            if (left && right) {
                moveForward();
            } else {
                stopMotors();
                delay_ms(500); // Pause before turning

                if (!left && right) {
                    turnRight();
                } else if (left && !right) {
                    turnLeft();
                } else {
                    turnRight(); // Default turn if both see obstacle
                }

                delay_ms(600); // Turning duration
                stopMotors();
                delay_ms(200);
            }
        } else {
            stopMotors(); // Ensure stop when bot is off
        }

        delay_ms(100); // Loop delay
    }

    return 0;
}