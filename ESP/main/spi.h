#ifndef SPI_H
#define SPI_H

#include "driver/gpio.h"
#include <stdint.h>

#define MAX_WAIT_CYCLES 1000

#define SPI_HOST SPI2_HOST

#define PIN_MOSI GPIO_NUM_11
#define PIN_MISO GPIO_NUM_13
#define PIN_SCLK GPIO_NUM_12
#define PIN_CS   GPIO_NUM_10
#define PIN_IRQ  GPIO_NUM_14

typedef enum {
    NOP            = 0x0000,
    READ_RAM       = 0x0001,
    WRITE_RAM      = 0x0002,
    READ_REGISTER  = 0x0003,
    WRITE_REGISTER = 0x0004,
    SET_BREAKPOINT = 0x0005,
    READ_STATUS    = 0x0006,
    HALT_CPU       = 0x0007,
    START_CPU      = 0x0008,
    STEP_ONE       = 0x0009,
    READ_CPU_STATE = 0x000A,
    CLEAR_RAM      = 0x000B,
} spi_cmd_t;

typedef enum {
    REG_R0  = 0x0000,
    REG_R1  = 0x0001,
    REG_R2  = 0x0002,
    REG_R3  = 0x0003,
    REG_R4  = 0x0004,
    REG_R5  = 0x0005,
    REG_R6  = 0x0006,
    REG_R7  = 0x0007,
    REG_R8  = 0x0008,
    REG_R9  = 0x0009,
    REG_R10 = 0x000A,
    REG_R11 = 0x000B,
    REG_R12 = 0x000C,
    REG_R13 = 0x000D,
    REG_R14 = 0x000E,
    REG_R15 = 0x000F,

    REG_PC                 = 0x8000,
    REG_SP                 = 0x8001,
    REG_FLAGS              = 0x8002, /* Read only */
    REG_CPU_STATE          = 0x8003, /* Read only */
    REG_INSTRUCTION        = 0x8004, /* Read only */
    REG_BREAKPOINT_ADDRESS = 0x8005, /* Read only */
    REG_BREAKPOINT_ENABLED = 0x8006, /* Read only */
} reg_index_t;

typedef enum {
    SUCCESS             = 0,
    NO_COMMANDS_RAN     = 1,
    COMMAND_SENT        = 2,
    ERR_CPU_BUSY        = 3,
    ERR_INVALID_COMMAND = 4,
    ERR_INVALID_STATE   = 5,
} spi_status_t;

typedef enum {
    CPU_RUNNING               = 0,
    CPU_HALTED_BY_SPI         = 1,
    CPU_HALTED_BY_BREAKPOINT  = 2,
    CPU_HALTED_BY_INSTRUCTION = 3,
} cpu_run_state_t;

typedef enum {
    CPU_FETCH  = 0,
    CPU_EXEC   = 1,
    CPU_MEM_WB = 2,
} cpu_phase_t;

typedef union {
    uint16_t raw;

    struct __attribute__((packed)) {
        uint16_t halted           : 1;
        cpu_phase_t phase         : 2;
        cpu_run_state_t run_state : 2;
        uint16_t reserved         : 11;
    };
} cpu_state_t;


void spi_init();

esp_err_t read_ram(uint16_t addr, uint16_t *res);
esp_err_t write_ram(uint16_t addr, uint16_t val);
esp_err_t clear_ram();

esp_err_t read_register(reg_index_t idx, uint16_t *res);
esp_err_t write_register(reg_index_t idx, uint16_t val);

esp_err_t halt();
esp_err_t start();
esp_err_t step();
esp_err_t set_breakpoint(uint16_t addr);

esp_err_t cpu_state(cpu_state_t *res);
esp_err_t status(spi_status_t *res);

#endif // SPI_H