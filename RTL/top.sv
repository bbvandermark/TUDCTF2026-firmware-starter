module top (
    input  logic clk,
    input  logic sck,
    input  logic cs,
    input  logic mosi,
    output logic miso,
    output logic irq,
    output logic [10:0] leds
);

    import spi_pkg::*;

    logic rst = 1'b0;

    typedef enum logic [1:0] {
        RUNNING,
        HALTED_BY_SPI,
        HALTED_BY_BREAKPOINT,
        HALTED_BY_INSTRUCTION
    } run_state_t;
    run_state_t run_state = HALTED_BY_SPI;
    logic halted;
    logic [15:0] breakpoint_addr = 16'b0;
    logic breakpoint_enabled = 1'b0;
    logic breakpoint_skip = 1'b0;
    logic breakpoint_hit;
    cpu_request_t spi_request;
    logic spi_release_toggle;
    logic spi_release_ack = 1'b0;
    logic release_meta = 1'b0;
    logic release_cpu = 1'b0;
    logic request_valid_meta = 1'b0;
    logic request_valid_cpu = 1'b0;
    logic request_captured = 1'b0;
    cpu_request_t request_cpu = NONE;
    logic spi_done = 1'b0;
    logic [15:0] spi_argv0;
    logic [15:0] spi_argv1;
    logic [15:0] spi_argv0_cpu;
    logic [15:0] spi_argv1_cpu;
    logic [15:0] spi_response = 16'b0;
    logic ram_read_pending = 1'b0;
    logic [13:0] clear_addr = 14'b0;
    logic ram_spi_req;
    logic ram_spi_we;
    logic [15:0] ram_spi_data;
    logic ram_spi_ready;
    logic [13:0] spi_physical_addr;

    logic [15:0] pc_addr;
    logic        pc_debug_write = 1'b0;
    logic        pc_redirect_pending;
    logic [15:0] pc_imm_value;
    logic [2:0]  pc_mode;
    logic [2:0]  decoded_pc_mode;
    logic        pc_imm_mux;
    logic [7:0]  pc_imm;
    logic [15:0] instr;
    typedef enum logic [1:0] {FETCH, EXEC, MEM_WB} cpu_state_t;
    cpu_state_t state;

    logic [3:0]  rf_idx_1;
    logic [3:0]  rf_idx_2;
    logic [3:0]  rf_idx_write;
    logic [7:0]  rf_in;
    logic [15:0] rf_out_1;
    logic [15:0] rf_out_2;
    logic [15:0] rf_debug_data;
    logic        rf_debug_write = 1'b0;
    logic        alu_use_imm_idx_2;
    logic [7:0]  alu_b_lower;

    logic [15:0] alu_a;
    logic [15:0] alu_b;
    logic [15:0] alu_out;
    logic [3:0]  alu_op;
    logic        alu_zero;
    logic        alu_negative;
    logic        flag_zero;
    logic        flag_negative;
    logic        decoded_flag_write;
    logic        flag_write;

    logic [15:0] ram_addr;
    logic [15:0] ram_data_in;
    logic [15:0] ram_data;
    logic [15:0] ram_response;
    logic [15:0] memory_response;
    logic [15:0] led_response;
    logic [15:0] saved_ram_response;
    logic        ram_ready;
    logic        memory_ready = 1'b0;
    logic        led_ready = 1'b0;
    logic        led_req;
    logic [10:0] led_state = '0;
    logic        ram_pending = 1'b0;
    logic        ram_done = 1'b0;
    logic        ram_available;
    logic        ram_consumed;
    logic        ram_addr_mux;
    logic        ram_req;
    logic        ram_we;
    logic        decoded_ram_req;
    logic        decoded_ram_we;
    logic [15:0] sp;
    logic        sp_debug_write = 1'b0;
    logic signed [1:0] sp_change;
    logic        data_read;
    logic        decoded_halt;
    logic        decoded_cycle_read;
    logic [15:0] cycle_count;
    logic        instruction_complete;
    logic        execute_write;
    logic        execute_ready;

    logic [15:0] wb_data;
    logic [1:0]  wb_src;
    logic        rf_write_en;
    logic        rf_write_high_en;
    logic        rf_write_low_en;
    logic        rf_swap_en;

    spi u_spi (
        .sck      (sck),
        .cs       (cs),
        .mosi     (mosi),
        .miso     (miso),
        .request  (spi_request),
        .release_toggle(spi_release_toggle),
        .release_ack(spi_release_ack),
        .argv0    (spi_argv0),
        .argv1    (spi_argv1),
        .done     (spi_done),
        .response (spi_response)
    );

    pc u_pc (
        .clk           (clk),
        .rst           (rst),
        .halt          (halted),
        .debug_write_en(pc_debug_write),
        .debug_data    (spi_argv1_cpu),
        .mode          (pc_mode),
        .imm           (pc_imm_value),
        .zero          (flag_zero),
        .negative      (flag_negative),
        .addr          (pc_addr)
    );

    ram #(.ADDR_WIDTH(14)) u_ram (
        .clk     (clk),
        .req     (ram_req && !led_req),
        .we      (ram_we),
        .addr    (ram_addr[13:0]),
        .data_in (ram_data_in),
        .data    (memory_response),
        .req_b   (ram_spi_req),
        .we_b    (ram_spi_we),
        .addr_b  (spi_physical_addr),
        .data_in_b((request_cpu == spi_pkg::CLEAR_RAM) ? 16'b0 : spi_argv1_cpu),
        .data_b  (ram_spi_data),
        .ready_b (ram_spi_ready)
    );

    always_ff @(posedge clk or negedge rst) begin
        if (!rst)
            memory_ready <= 1'b0;
        else
            memory_ready <= ram_req && !led_req;
    end

    decoder u_decoder (
        .instr                 (instr),
        .alu_op                (alu_op),
        .rf_idx_1              (rf_idx_1),
        .rf_idx_2              (rf_idx_2),
        .rf_idx_write          (rf_idx_write),
        .rf_in                 (rf_in),
        .rf_write_en           (rf_write_en),
        .rf_write_high_en      (rf_write_high_en),
        .rf_write_low_en       (rf_write_low_en),
        .rf_swap_en            (rf_swap_en),
        .flag_write_en         (decoded_flag_write),
        .halt_instruction      (decoded_halt),
        .cycle_read            (decoded_cycle_read),
        .alu_use_imm_idx_2     (alu_use_imm_idx_2),
        .alu_b_lower           (alu_b_lower),
        .pc_mode               (decoded_pc_mode),
        .pc_imm_mux            (pc_imm_mux),
        .pc_imm                (pc_imm),
        .ram_addr_mux          (ram_addr_mux),
        .ram_we                (decoded_ram_we),
        .ram_req               (decoded_ram_req),
        .sp_change             (sp_change),
        .wb_src                (wb_src)
    );

    rf u_rf (
        .clk           (clk),
        .rst           (rst),
        .in            (wb_data),
        .idx_1         (rf_idx_1),
        .idx_2         (rf_idx_2),
        .idx_write     (rf_idx_write),
        .write_en      (execute_write),
        .write_low_en  (!halted && (state == EXEC) && execute_ready && rf_write_low_en),
        .write_high_en (!halted && (state == EXEC) && execute_ready && rf_write_high_en),
        .swap_en       (!halted && (state == EXEC) && execute_ready && rf_swap_en),
        .debug_idx     (spi_argv0_cpu[3:0]),
        .debug_in      (spi_argv1_cpu),
        .debug_write_en(rf_debug_write),
        .debug_out     (rf_debug_data),
        .out_1         (rf_out_1),
        .out_2         (rf_out_2)
    );

    alu u_alu (
        .a        (alu_a),
        .b        (alu_b),
        .op       (alu_op),
        .out      (alu_out),
        .zero     (alu_zero),
        .negative (alu_negative),
        .carry    (),
        .overflow (),
        .fault    ()
    );

    assign spi_physical_addr = (request_cpu == spi_pkg::CLEAR_RAM)
        ? clear_addr : spi_argv0_cpu[13:0];
    always_ff @(posedge clk or negedge rst) begin
        if (!rst)
            cycle_count <= 16'b0;
        else
            cycle_count <= cycle_count + 16'd1;
    end

    always_ff @(posedge clk) begin
        rst <= 1'b1;
        request_valid_meta <= (spi_request != NONE);
        request_valid_cpu <= request_valid_meta;
        release_meta <= spi_release_toggle;
        release_cpu <= release_meta;
        if (breakpoint_hit)
            run_state <= HALTED_BY_BREAKPOINT;
        if (!halted && (state == FETCH) && ram_available)
            breakpoint_skip <= 1'b0;
        if (release_cpu != spi_release_ack) begin
            spi_release_ack <= release_cpu;
            request_captured <= 1'b0;
            request_cpu <= NONE;
            spi_done <= 1'b0;
            ram_read_pending <= 1'b0;
            clear_addr <= 14'b0;
            rf_debug_write <= 1'b0;
            pc_debug_write <= 1'b0;
            sp_debug_write <= 1'b0;
        end else if (!request_valid_cpu) begin
            request_captured <= 1'b0;
            request_cpu <= NONE;
            spi_done <= 1'b0;
            ram_read_pending <= 1'b0;
            clear_addr <= 14'b0;
            rf_debug_write <= 1'b0;
            pc_debug_write <= 1'b0;
            sp_debug_write <= 1'b0;
        end else if (!request_captured && spi_request != NONE) begin
            request_cpu <= spi_request;
            spi_argv0_cpu <= spi_argv0;
            spi_argv1_cpu <= spi_argv1;
            request_captured <= 1'b1;
        end else if (!spi_done) begin
            case (request_cpu)
                READ_RAM: begin
                    if (!ram_read_pending)
                        ram_read_pending <= 1'b1;
                    else if (ram_spi_ready) begin
                        spi_response <= ram_spi_data;
                        spi_done <= 1'b1;
                    end
                end
                WRITE_RAM: spi_done <= 1'b1;
                CLEAR_RAM: begin
                    if (clear_addr == 14'h3fff)
                        spi_done <= 1'b1;
                    else
                        clear_addr <= clear_addr + 1'b1;
                end
                READ_REGISTER: begin
                    case (spi_argv0_cpu)
                        16'h8000: spi_response <= pc_addr;
                        16'h8001: spi_response <= sp;
                        16'h8002: spi_response <= {14'b0, flag_negative, flag_zero};
                        16'h8003: spi_response <= {11'b0, run_state, state, halted};
                        16'h8004: spi_response <= instr;
                        16'h8005: spi_response <= breakpoint_addr;
                        16'h8006: spi_response <= {15'b0, breakpoint_enabled};
                        default: spi_response <= rf_debug_data;
                    endcase
                    spi_done <= 1'b1;
                end
                READ_CPU_STATE: begin
                    spi_response <= {11'b0, run_state, state, halted};
                    spi_done <= 1'b1;
                end
                WRITE_REGISTER: begin
                    if (rf_debug_write || pc_debug_write || sp_debug_write) begin
                        rf_debug_write <= 1'b0;
                        pc_debug_write <= 1'b0;
                        sp_debug_write <= 1'b0;
                        spi_done <= 1'b1;
                    end else begin
                        case (spi_argv0_cpu)
                            16'h8000: if (!ram_pending || ram_available)
                                pc_debug_write <= 1'b1;
                            16'h8001: sp_debug_write <= 1'b1;
                            16'h8002, 16'h8003, 16'h8004,
                            16'h8005, 16'h8006: spi_done <= 1'b1;
                            default: rf_debug_write <= 1'b1;
                        endcase
                    end
                end
                SET_BREAKPOINT: begin
                    if (breakpoint_enabled && (breakpoint_addr == spi_argv0_cpu))
                        breakpoint_enabled <= 1'b0;
                    else begin
                        breakpoint_addr <= spi_argv0_cpu;
                        breakpoint_enabled <= 1'b1;
                    end
                    breakpoint_skip <= 1'b0;
                    spi_done <= 1'b1;
                end
                HALT_CPU: begin
                    run_state <= HALTED_BY_SPI;
                    breakpoint_skip <= 1'b0;
                    spi_done <= 1'b1;
                end
                START_CPU: begin
                    if ((run_state == HALTED_BY_BREAKPOINT) || breakpoint_hit)
                        breakpoint_skip <= 1'b1;
                    run_state <= RUNNING;
                    spi_done <= 1'b1;
                end
                STEP_ONE: begin
                    if (halted) begin
                        if ((run_state == HALTED_BY_BREAKPOINT) || breakpoint_hit)
                            breakpoint_skip <= 1'b1;
                        run_state <= RUNNING;
                    end else if (instruction_complete) begin
                        run_state <= HALTED_BY_SPI;
                        spi_done <= 1'b1;
                    end
                end
                default: ;
            endcase
        end
        if (!halted && (state == EXEC) && decoded_halt)
            run_state <= HALTED_BY_INSTRUCTION;
    end

    always_ff @(posedge clk or negedge rst) begin
        if (!rst) begin
            state <= FETCH;
            instr <= 16'b0;
            sp <= 16'b0;
        end else begin
            if (sp_debug_write)
                sp <= spi_argv1_cpu;
            if (pc_debug_write) begin
                instr <= 16'b0;
                state <= FETCH;
            end else if (!halted) begin
                case (state)
                    FETCH: begin
                        if (ram_available) begin
                            instr <= ram_data;
                            state <= EXEC;
                        end
                    end
                    EXEC: if (execute_ready) begin
                        if (data_read) begin
                            state <= MEM_WB;
                        end else begin
                            state <= FETCH;
                        end
                        if (decoded_ram_req && !sp_debug_write)
                            sp <= sp + {{14{sp_change[1]}}, sp_change};
                    end
                    MEM_WB: if (ram_available) state <= FETCH;
                    default: state <= FETCH;
                endcase
            end
        end
    end

    always_ff @(posedge clk) begin
        if (pc_debug_write) begin
            ram_pending <= 1'b0;
            ram_done <= 1'b0;
        end else begin
            if (ram_req)
                ram_pending <= 1'b1;
            if (ram_ready) begin
                saved_ram_response <= ram_response;
                ram_done <= 1'b1;
            end
            if (ram_consumed) begin
                ram_pending <= 1'b0;
                ram_done <= 1'b0;
            end
        end
    end

    assign ram_available = ram_ready || ram_done;
    assign ram_data = ram_ready ? ram_response : saved_ram_response;
    assign ram_consumed = !halted && ram_available &&
        ((state == FETCH) || (state == MEM_WB) ||
         ((state == EXEC) && decoded_ram_req && decoded_ram_we));

    assign breakpoint_hit = (run_state == RUNNING) && (state == FETCH) &&
        breakpoint_enabled && (pc_addr == breakpoint_addr) && !breakpoint_skip;
    assign pc_redirect_pending = request_captured && !spi_done &&
        (request_cpu == WRITE_REGISTER) && (spi_argv0_cpu == 16'h8000);
    assign halted = (run_state != RUNNING) || breakpoint_hit || pc_redirect_pending;
    assign irq = (run_state == HALTED_BY_INSTRUCTION);
    assign data_read = decoded_ram_req && !decoded_ram_we;
    assign execute_ready = !decoded_ram_req || !decoded_ram_we || ram_available;
    assign instruction_complete = !halted &&
        (((state == MEM_WB) && ram_available) ||
         ((state == EXEC) && execute_ready && !data_read));

    always_comb begin
        if (state == FETCH)
            ram_addr = pc_addr;
        else if (ram_addr_mux) begin
            if (sp_change < 0)
                ram_addr = sp - 16'd1;
            else
                ram_addr = sp;
        end else
            ram_addr = rf_out_2;
    end

    assign ram_data_in = rf_out_1;
    assign ram_we = !halted && (state == EXEC) && decoded_ram_we;
    assign ram_req = !halted && !ram_pending &&
        ((state == FETCH) || ((state == EXEC) && decoded_ram_req));
    assign led_req = ram_req && (state == EXEC) && (ram_addr == 16'hffff);
    assign leds = led_state;
    assign ram_ready = memory_ready || led_ready;
    assign ram_response = led_ready ? led_response : memory_response;

    always_ff @(posedge clk or negedge rst) begin
        if (!rst) begin
            led_state <= '0;
            led_response <= 16'b0;
            led_ready <= 1'b0;
        end else begin
            led_ready <= led_req;
            if (led_req) begin
                led_response <= {5'b0, led_state};
                if (ram_we)
                    led_state <= ram_data_in[10:0];
            end
        end
    end
    assign ram_spi_req = request_captured && !spi_done &&
        ((request_cpu == WRITE_RAM) ||
         (request_cpu == CLEAR_RAM) ||
         ((request_cpu == READ_RAM) && !ram_read_pending));
    assign ram_spi_we = (request_cpu == WRITE_RAM) || (request_cpu == CLEAR_RAM);

    assign execute_write = !halted && rf_write_en &&
        (((state == EXEC) && execute_ready && !data_read) ||
         ((state == MEM_WB) && ram_available));

    always_comb begin
        wb_data = 16'b0;
        case (wb_src)
            2'b00: wb_data = alu_out;
            2'b01: wb_data = {8'b0, rf_in};
            2'b10: wb_data = ram_data;
            2'b11: wb_data = rf_out_1;
        endcase

        if (decoded_cycle_read)
            wb_data = cycle_count;

        if (rf_write_low_en || rf_write_high_en)
            wb_data = {8'b0, rf_in};
    end

    assign alu_a = rf_out_1;
    assign alu_b = alu_use_imm_idx_2 ? {8'b0, alu_b_lower} : rf_out_2;
    assign flag_write = !halted && (state == EXEC) && execute_ready && decoded_flag_write;

    always_ff @(posedge clk or negedge rst) begin
        if (!rst) begin
            flag_zero <= 1'b0;
            flag_negative <= 1'b0;
        end else if (flag_write) begin
            flag_zero <= alu_zero;
            flag_negative <= alu_negative;
        end
    end

    assign pc_mode = ((state == EXEC) && execute_ready) ? decoded_pc_mode : 3'b000;
    assign pc_imm_value = ((state == EXEC) && execute_ready)
        ? (pc_imm_mux ? {8'b0, pc_imm} : rf_out_1)
        : 16'b0;

endmodule
