`timescale 1ns/1ps
// ============================================================================
// AMD Xilinx / ZynqUltraScalePlus_Reference - Complete ADS1299 FPGA Acquisition & Streaming Demo
// ============================================================================
// Synthesizable top-level example wiring the shared reference modules:
//   - ads1299_spi_master  (SPI Mode 1: CPOL=0, CPHA=1, MSB-first)
//   - ads1299_controller  (opaque byte transaction controller + t_SCCS CS hold)
//   - frame_parser        (27-byte ADS1299-8 status + 8x24-bit channel unpacker)
// plus timing-closed hardware acquisition & streaming blocks:
//   - 32-bit power-on reset timer (supports full 128 ms t_POR at 50-200 MHz)
//   - 2-FF metastability synchronizer + 2-cycle digital glitch filter on DRDY
//   - 1-byte-per-UART-byte streaming CRC-16/CCITT-FALSE (zero 360-stage XOR cone,
//     100% non-blocking sequential assignments for clean synthesis timing closure)
//   - Overflow tracking (FLAGS[6] = 0x40 + monotonic sequence counter)
//   - 921600-baud default 8N1 UART TX engine streaming directly to pc_tools/python
// ============================================================================
module ads1299_fpga_demo_top #(
    parameter integer CLK_HZ       = 50000000,
    parameter integer SPI_DIV      = 25,       // SCLK = CLK_HZ / (2 * SPI_DIV)
    parameter integer UART_BAUD    = 921600,   // >= 230400 required for 250 SPS 49B
    parameter integer POR_CYCLES   = 1000,     // 32-bit counter; set 6_400_000 for 128 ms @ 50 MHz
    parameter integer CS_HOLD_CLKS = 2         // t_SCCS CS hold cycles after final SCLK
) (
    input  wire clk,
    input  wire rst_n,
    input  wire ads_drdy_n,
    input  wire ads_miso,
    output wire ads_sclk,
    output wire ads_mosi,
    output wire ads_cs_n,
    output reg  ads_pwdn_n,
    output reg  ads_reset_n,
    output reg  ads_start,
    output reg  uart_tx,
    output reg  led_locked,
    output reg  led_streaming,
    output reg  led_error
);
    localparam integer UART_DIV = (CLK_HZ / UART_BAUD) > 2 ? (CLK_HZ / UART_BAUD) : 2;
    localparam integer US_DIV   = (CLK_HZ / 1000000) > 1 ? (CLK_HZ / 1000000) : 1;

    // Microsecond timestamp counter
    reg [15:0] us_prescale;
    reg [31:0] timestamp_us;
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            us_prescale  <= 16'd0;
            timestamp_us <= 32'd0;
        end else if (us_prescale >= (US_DIV - 1)) begin
            us_prescale  <= 16'd0;
            timestamp_us <= timestamp_us + 32'd1;
        end else begin
            us_prescale <= us_prescale + 16'd1;
        end
    end

    // 2-FF DRDY synchronizer + 2-sample glitch filter + falling-edge detector
    reg [1:0] drdy_meta;
    reg       drdy_clean;
    reg       drdy_prev;
    wire      drdy_falling = drdy_prev && !drdy_clean;
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            drdy_meta  <= 2'b11;
            drdy_clean <= 1'b1;
            drdy_prev  <= 1'b1;
        end else begin
            drdy_meta <= {drdy_meta[0], ads_drdy_n};
            drdy_prev <= drdy_clean;
            if (drdy_meta[1] == drdy_meta[0])
                drdy_clean <= drdy_meta[1];
        end
    end

    // Shared reference SPI master, controller, and 27-byte frame parser
    reg        ctrl_req;
    reg  [7:0] ctrl_len;
    wire       ctrl_tx_ready;
    wire [7:0] ctrl_rx_byte;
    wire       ctrl_rx_valid;
    wire       ctrl_busy;
    wire       spi_start;
    wire [7:0] spi_tx;
    wire [7:0] spi_rx;
    wire       spi_busy;
    wire       spi_done;

    ads1299_spi_master #(.CLOCK_DIV(SPI_DIV)) u_spi (
        .clk(clk), .rst_n(rst_n),
        .start(spi_start), .tx_data(spi_tx),
        .rx_data(spi_rx), .busy(spi_busy), .done(spi_done),
        .sclk(ads_sclk), .mosi(ads_mosi), .miso(ads_miso)
    );

    ads1299_controller #(.CS_HOLD_CLKS(CS_HOLD_CLKS)) u_ctrl (
        .clk(clk), .rst_n(rst_n),
        .request(ctrl_req), .byte_count(ctrl_len),
        .tx_byte(8'h00), .tx_valid(ctrl_tx_ready), .tx_ready(ctrl_tx_ready),
        .rx_byte(ctrl_rx_byte), .rx_valid(ctrl_rx_valid),
        .cs_n(ads_cs_n), .spi_start(spi_start), .spi_tx(spi_tx),
        .spi_rx(spi_rx), .spi_busy(spi_busy), .spi_done(spi_done),
        .busy(ctrl_busy)
    );

    wire [23:0]  parsed_status;
    wire [191:0] parsed_channels;
    wire         parsed_valid;
    wire         parsed_err;

    frame_parser #(.CHANNEL_COUNT(8)) u_parser (
        .clk(clk), .rst_n(rst_n),
        .frame_start(ctrl_req),
        .byte_valid(ctrl_rx_valid), .byte_data(ctrl_rx_byte),
        .status(parsed_status), .channels(parsed_channels),
        .frame_valid(parsed_valid), .frame_error(parsed_err)
    );

    // Single-byte CRC-16/CCITT-FALSE step (8 XOR stages, evaluated once per UART byte)
    function [15:0] crc16_byte;
        input [15:0] crc_in;
        input [7:0]  data_in;
        reg   [15:0] c;
        integer k;
        begin
            c = crc_in ^ {data_in, 8'h00};
            for (k = 0; k < 8; k = k + 1) begin
                if (c[15]) c = {c[14:0], 1'b0} ^ 16'h1021;
                else       c = {c[14:0], 1'b0};
            end
            crc16_byte = c;
        end
    endfunction

    reg [7:0]  pkt_body [0:46];
    reg        pkt_sending;
    reg [5:0]  pkt_idx;
    reg [31:0] seq_num;
    reg        overflow_latched;
    reg [15:0] crc_running;
    reg [15:0] uart_cnt;
    reg [3:0]  uart_bit;
    reg [9:0]  uart_shift;
    reg        uart_busy;

    wire [7:0] next_tx_byte = (pkt_idx == 6'd47) ? crc_running[7:0] :
                              (pkt_idx == 6'd48) ? crc_running[15:8] :
                                                   pkt_body[pkt_idx];

    localparam [2:0] ST_POR   = 3'd0;
    localparam [2:0] ST_RESET = 3'd1;
    localparam [2:0] ST_IDLE  = 3'd2;
    localparam [2:0] ST_READ  = 3'd3;

    reg [2:0]  state;
    reg [31:0] timer;
    integer    ci;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            state            <= ST_POR;
            timer            <= 32'd0;
            ads_pwdn_n       <= 1'b0;
            ads_reset_n      <= 1'b0;
            ads_start        <= 1'b0;
            ctrl_req         <= 1'b0;
            ctrl_len         <= 8'd27;
            pkt_sending      <= 1'b0;
            pkt_idx          <= 6'd0;
            seq_num          <= 32'd0;
            overflow_latched <= 1'b0;
            crc_running      <= 16'hFFFF;
            uart_tx          <= 1'b1;
            uart_cnt         <= 16'd0;
            uart_bit         <= 4'd0;
            uart_shift       <= 10'h3FF;
            uart_busy        <= 1'b0;
            led_locked       <= 1'b0;
            led_streaming    <= 1'b0;
            led_error        <= 1'b0;
            for (ci = 0; ci < 47; ci = ci + 1) pkt_body[ci] <= 8'h00;
        end else begin
            ctrl_req <= 1'b0;

            case (state)
                ST_POR: begin
                    ads_pwdn_n  <= 1'b1;
                    ads_reset_n <= 1'b0;
                    if (timer >= POR_CYCLES) begin
                        timer <= 32'd0;
                        state <= ST_RESET;
                    end else begin
                        timer <= timer + 32'd1;
                    end
                end
                ST_RESET: begin
                    ads_reset_n <= 1'b1;
                    if (timer >= POR_CYCLES) begin
                        ads_start  <= 1'b1;
                        led_locked <= 1'b1;
                        state      <= ST_IDLE;
                    end else begin
                        timer <= timer + 32'd1;
                    end
                end
                ST_IDLE: begin
                    if (drdy_falling && !ctrl_busy) begin
                        ctrl_len <= 8'd27;
                        ctrl_req <= 1'b1;
                        state    <= ST_READ;
                    end
                end
                ST_READ: begin
                    if (!ctrl_busy && !ctrl_req) begin
                        state <= ST_IDLE;
                    end
                end
                default: state <= ST_POR;
            endcase

            if (parsed_err) begin
                led_error <= 1'b1;
            end

            // Snapshot valid 27-byte frame using 100% non-blocking registers
            if (parsed_valid) begin
                seq_num <= seq_num + 32'd1;
                if (pkt_sending) begin
                    overflow_latched <= 1'b1;
                end else begin
                    pkt_body[0]  <= 8'hA5;
                    pkt_body[1]  <= 8'h5A;
                    pkt_body[2]  <= 8'h00;
                    pkt_body[3]  <= overflow_latched ? 8'h40 : 8'h00;
                    pkt_body[4]  <= seq_num[7:0];
                    pkt_body[5]  <= seq_num[15:8];
                    pkt_body[6]  <= seq_num[23:16];
                    pkt_body[7]  <= seq_num[31:24];
                    pkt_body[8]  <= timestamp_us[7:0];
                    pkt_body[9]  <= timestamp_us[15:8];
                    pkt_body[10] <= timestamp_us[23:16];
                    pkt_body[11] <= timestamp_us[31:24];
                    pkt_body[12] <= parsed_status[23:16];
                    pkt_body[13] <= parsed_status[15:8];
                    pkt_body[14] <= parsed_status[7:0];
                    for (ci = 0; ci < 8; ci = ci + 1) begin
                        pkt_body[15 + ci*4 + 0] <= parsed_channels[191 - ci*24 - 16 -: 8];
                        pkt_body[15 + ci*4 + 1] <= parsed_channels[191 - ci*24 - 8  -: 8];
                        pkt_body[15 + ci*4 + 2] <= parsed_channels[191 - ci*24      -: 8];
                        pkt_body[15 + ci*4 + 3] <= {8{parsed_channels[191 - ci*24]}};
                    end
                    overflow_latched <= 1'b0;
                    crc_running      <= 16'hFFFF;
                    pkt_sending      <= 1'b1;
                    pkt_idx          <= 6'd0;
                    led_streaming    <= 1'b1;
                end
            end

            // UART 8N1 transmitter + 1-byte-at-a-time streaming CRC-16
            if (uart_busy) begin
                if (uart_cnt >= (UART_DIV - 1)) begin
                    uart_cnt <= 16'd0;
                    if (uart_bit == 4'd9) begin
                        uart_busy <= 1'b0;
                        uart_tx   <= 1'b1;
                    end else begin
                        uart_tx    <= uart_shift[0];
                        uart_shift <= {1'b1, uart_shift[9:1]};
                        uart_bit   <= uart_bit + 4'd1;
                    end
                end else begin
                    uart_cnt <= uart_cnt + 16'd1;
                end
            end else if (pkt_sending) begin
                uart_shift <= {2'b11, next_tx_byte};
                uart_busy  <= 1'b1;
                uart_bit   <= 4'd0;
                uart_cnt   <= 16'd0;
                uart_tx    <= 1'b0;
                if (pkt_idx >= 6'd2 && pkt_idx <= 6'd46) begin
                    crc_running <= crc16_byte(crc_running, pkt_body[pkt_idx]);
                end
                if (pkt_idx == 6'd48) begin
                    pkt_sending <= 1'b0;
                end else begin
                    pkt_idx <= pkt_idx + 6'd1;
                end
            end
        end
    end
endmodule
