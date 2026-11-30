#include "spi.h"
#include "logger.h"
#include "utils.h"

#include "driver/spi_master.h"

static spi_device_handle_t spi;

void spi_init(){
    logger_log(SPI, "Initializing coprocessor SPI bus");
    spi_bus_config_t buscfg = {
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = PIN_MISO,
        .sclk_io_num = PIN_SCLK,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 4096
    };
    ESP_ERROR_CHECK(spi_bus_initialize(
        SPI_HOST,
        &buscfg,
        SPI_DMA_DISABLED
    ));

    logger_log(SPI, "Initializing coprocessor SPI device");
    spi_device_interface_config_t devcfg = {
        .clock_speed_hz = 40 * 1000 * 1000,
        .mode = 0,
        .spics_io_num = -1,
        .queue_size = 1
    };
    ESP_ERROR_CHECK(spi_bus_add_device(
        SPI_HOST,
        &devcfg,
        &spi
    ));

    logger_log(SPI, "Initializing coprocessor SPI CS GPIO");
    ESP_ERROR_CHECK(reset_pin(PIN_CS, 1, true));
    ESP_ERROR_CHECK(reset_pin(PIN_IRQ, 0, false));
}

typedef enum {
    OP_EXCHANGE,
    OP_WAIT_UNTIL_READY
} spi_op_type_t;

typedef struct {
    spi_op_type_t type;
    uint16_t send;
    uint16_t *receive;
} spi_op_t;

esp_err_t exchange_word(uint16_t out, uint16_t *in) {
    uint16_t tx = __builtin_bswap16(out);
    uint16_t rx = 0;

    spi_transaction_t transaction = {
        .length = 16,
        .tx_buffer = &tx,
        .rx_buffer = &rx
    };

    esp_err_t res = spi_device_polling_transmit(spi, &transaction);
    if(in != NULL){
        *in = __builtin_bswap16(rx);
    }

    return res;
}

esp_err_t execute_transaction(spi_op_t ops[], size_t count, bool preflight){
    esp_err_t err = gpio_set_level(PIN_CS, 0);
    if (err != ESP_OK) {
        return err;
    }

    if(preflight){
        uint16_t raw;
        err = exchange_word(READ_STATUS, NULL);
        if(err != ESP_OK){
            goto done;
        }
        err = exchange_word(0, &raw);
        if(err != ESP_OK){
            goto done;
        }
        if(((spi_status_t)raw) == ERR_CPU_BUSY){
            err = ESP_ERR_NOT_FINISHED;
            goto done;
        }
    }

    uint16_t ready = 0;
    int tries = 0;
    for(size_t i = 0l; i < count; i++){
        switch(ops[i].type){
            case OP_EXCHANGE:
                err = exchange_word(ops[i].send, ops[i].receive);
                break;
            case OP_WAIT_UNTIL_READY:
                while(!ready){
                    if(tries >= MAX_WAIT_CYCLES){
                        err = ESP_ERR_TIMEOUT;
                        goto done;
                    }
                    err = exchange_word(0, &ready);
                    if(err != ESP_OK){
                        goto done;
                    }
                    tries++;
                }
                break;
        }
        if(err != ESP_OK){
            goto done;
        }
    }

done:
    if (err == ESP_OK) {
        err = gpio_set_level(PIN_CS, 1);
    } else {
        gpio_set_level(PIN_CS, 1);
    }
    logger_log(SPI, "Transaction returned %s (%d)", esp_err_to_name(err), (int)err);
    return err;
}

esp_err_t read_ram(uint16_t addr, uint16_t *res){
    logger_log(SPI, "Reading RAM at 0x%04x", (unsigned)addr);
    spi_op_t ops[] = {
        { .type = OP_EXCHANGE, .send = READ_RAM },
        { .type = OP_EXCHANGE, .send = addr },
        { .type = OP_WAIT_UNTIL_READY },
        { .type = OP_EXCHANGE, .receive = res },
    };
    return execute_transaction(ops, sizeof(ops) / sizeof(ops[0]), true);
}
esp_err_t write_ram(uint16_t addr, uint16_t val){
    logger_log(SPI, "Writing RAM at 0x%04x: 0x%04x", (unsigned)addr, (unsigned)val);
    spi_op_t ops[] = {
        { .type = OP_EXCHANGE, .send = WRITE_RAM },
        { .type = OP_EXCHANGE, .send = addr },
        { .type = OP_EXCHANGE, .send = val }
    };
    return execute_transaction(ops, sizeof(ops) / sizeof(ops[0]), true);
}
esp_err_t clear_ram(){
    logger_log(SPI, "Clearing RAM");
    spi_op_t ops[] = {
        { .type = OP_EXCHANGE, .send = CLEAR_RAM }
    };
    return execute_transaction(ops, sizeof(ops) / sizeof(ops[0]), true);
}
esp_err_t read_register(reg_index_t idx, uint16_t *res){
    logger_log(SPI, "Reading register %u", (unsigned)idx);
    spi_op_t ops[] = {
        { .type = OP_EXCHANGE, .send = READ_REGISTER },
        { .type = OP_EXCHANGE, .send = idx },
        { .type = OP_WAIT_UNTIL_READY },
        { .type = OP_EXCHANGE, .receive = res }
    };
    return execute_transaction(ops, sizeof(ops) / sizeof(ops[0]), true);
}
esp_err_t write_register(reg_index_t idx, uint16_t val){
    logger_log(SPI, "Writing register %u: 0x%04x", (unsigned)idx, (unsigned)val);
    spi_op_t ops[] = {
        { .type = OP_EXCHANGE, .send = WRITE_REGISTER },
        { .type = OP_EXCHANGE, .send = idx },
        { .type = OP_EXCHANGE, .send = val }
    };
    return execute_transaction(ops, sizeof(ops) / sizeof(ops[0]), true);
}

esp_err_t halt(){
    logger_log(SPI, "Halting CPU");
    spi_op_t ops[] = {
        { .type = OP_EXCHANGE, .send = HALT_CPU }
    };
    return execute_transaction(ops, sizeof(ops) / sizeof(ops[0]), true);
}
esp_err_t start(){
    logger_log(SPI, "Starting CPU");
    spi_op_t ops[] = {
        { .type = OP_EXCHANGE, .send = START_CPU }
    };
    return execute_transaction(ops, sizeof(ops) / sizeof(ops[0]), true);
}
esp_err_t step(){
    logger_log(SPI, "Stepping CPU");
    spi_op_t ops[] = {
        { .type = OP_EXCHANGE, .send = STEP_ONE }
    };
    return execute_transaction(ops, sizeof(ops) / sizeof(ops[0]), true);
}
esp_err_t set_breakpoint(uint16_t addr){
    logger_log(SPI, "Setting breakpoint at 0x%04x", (unsigned)addr);
    spi_op_t ops[] = {
        { .type = OP_EXCHANGE, .send = SET_BREAKPOINT },
        { .type = OP_EXCHANGE, .send = addr }
    };
    return execute_transaction(ops, sizeof(ops) / sizeof(ops[0]), true);
}

esp_err_t cpu_state(cpu_state_t *res){
    logger_log(SPI, "Reading CPU state");
    uint16_t raw;
    spi_op_t ops[] = {
        { .type = OP_EXCHANGE, .send = READ_CPU_STATE },
        { .type = OP_WAIT_UNTIL_READY },
        { .type = OP_EXCHANGE, .receive = &raw }
    };
    esp_err_t err = execute_transaction(ops, sizeof(ops) / sizeof(ops[0]), true);
    if (err == ESP_OK) {
        *res = (cpu_state_t) raw;
    }
    return err;
}
esp_err_t status(spi_status_t *res){
    logger_log(SPI, "Reading SPI status");
    uint16_t raw;
    spi_op_t ops[] = {
        { .type = OP_EXCHANGE, .send = READ_STATUS },
        { .type = OP_EXCHANGE, .receive = &raw }
    };
    esp_err_t err = execute_transaction(ops, sizeof(ops) / sizeof(ops[0]), false);
    if (err == ESP_OK) {
        *res = (spi_status_t) raw;
    }
    return err;
}
