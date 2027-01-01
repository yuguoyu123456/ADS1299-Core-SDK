`timescale 1ns/1ps
// ============================================================================
// AMD Xilinx / ZynqUltraScalePlus_Reference - Complete ADS1299 FPGA Acquisition & Streaming Demo
// ============================================================================
// Complete synthesizable top-level example wiring the shared reference modules:
//   - ads1299_spi_master  (SPI Mode 1: CPOL=0, CPHA=1, MSB-first)
//   - ads1299_controller  (opaque byte transaction controller, CS management)
//   - frame_parser        (27-byte ADS1299-8 status + 8x24-bit channel unpacker)
// plus hardware acquisition & streaming blocks:
//   - Power-on reset & ADS1299 PWDN/RESET/START control sequencing
//   - 2-FF metastability synchronizer & falling-edge detector for active-low DRDY
//   - Continuous 27-byte frame capture triggered on every DRDY falling edge
//   - Canonical 49-byte packetizer (0xA5, 0x5A, ver=0x00, flags, seq, ts_us,
//     3-byte status, 8x32-bit sign-extended channels, CRC-16/CCITT-FALSE)
//   - Parameterized 8N1 UART TX engine streaming directly to pc_tools/python
// ============================================================================
module ads1299_fpga_demo_top #(
    parameter integer CLK_HZ      = 50000000,
    parameter integer SPI_DIV     = 25,       // SCLK = CLK_HZ / (2 * SPI_DIV)
    parameter integer UART_BAUD   = 115200,
    parameter integer POR_CYCLES  = 1000      // Shortened for sim; increase on board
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

    // ------------------------------------------------------------------------
    // Microsecond timestamp counter
    // ------------------------------------------------------------------------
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

    // ------------------------------------------------------------------------
    // 2-FF DRDY synchronizer + falling-edge detector
    // ------------------------------------------------------------------------
    reg [2:0] drdy_sync;
    wire drdy_falling = (drdy_sync[2] == 1'b1) && (drdy_sync[1] == 1'b0);
    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) drdy_sync <= 3'b111;
        else        drdy_sync <= {drdy_sync[1:0], ads_drdy_n};
    end

    // ------------------------------------------------------------------------
    // Shared reference SPI master, controller, and 27-byte frame parser
    // ------------------------------------------------------------------------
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

    ads1299_controller u_ctrl (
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

    // ------------------------------------------------------------------------
    // CRC-16/CCITT-FALSE byte update helper (poly 0x1021, init 0xFFFF)
    // ------------------------------------------------------------------------
    function [15:0] crc16_next;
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
            crc16_next = c;
        end
    endfunction

    // ------------------------------------------------------------------------
    // 49-byte canonical packet buffer + UART 8N1 TX engine
    // ------------------------------------------------------------------------
    reg [7:0]  pkt_buf [0:48];
    reg        pkt_sending;
    reg [5:0]  pkt_idx;
    reg [31:0] seq_num;
    reg [15:0] uart_cnt;
    reg [3:0]  uart_bit;
    reg [9:0]  uart_shift;
    reg        uart_busy;

    // Sign-extend one 24-bit channel into little-endian 32-bit wire bytes
    reg [23:0] ch_word;
    reg [31:0] ch_sext;
    reg [15:0] crc_acc;
    integer    ci;

    // Acquisition + reset FSM
    localparam [2:0] ST_POR   = 3'd0;
    localparam [2:0] ST_RESET = 3'd1;
    localparam [2:0] ST_IDLE  = 3'd2;
    localparam [2:0] ST_READ  = 3'd3;

    reg [2:0]  state;
    reg [15:0] timer;

    always @(posedge clk or negedge rst_n) begin
        if (!rst_n) begin
            state         <= ST_POR;
            timer         <= 16'd0;
            ads_pwdn_n    <= 1'b0;
            ads_reset_n   <= 1'b0;
            ads_start     <= 1'b0;
            ctrl_req      <= 1'b0;
            ctrl_len      <= 8'd27;
            pkt_sending   <= 1'b0;
            pkt_idx       <= 6'd0;
            seq_num       <= 32'd0;
            uart_tx       <= 1'b1;
            uart_cnt      <= 16'd0;
            uart_bit      <= 4'd0;
            uart_shift    <= 10'h3FF;
            uart_busy     <= 1'b0;
            led_locked    <= 1'b0;
            led_streaming <= 1'b0;
            led_error     <= 1'b0;
        end else begin
            ctrl_req <= 1'b0;

            case (state)
                ST_POR: begin
                    ads_pwdn_n  <= 1'b1;
                    ads_reset_n <= 1'b0;
                    if (timer >= POR_CYCLES[15:0]) begin
                        timer <= 16'd0;
                        state <= ST_RESET;
                    end else begin
                        timer <= timer + 16'd1;
                    end
                end
                ST_RESET: begin
                    ads_reset_n <= 1'b1;
                    if (timer >= POR_CYCLES[15:0]) begin
                        ads_start  <= 1'b1;
                        led_locked <= 1'b1;
                        state      <= ST_IDLE;
                    end else begin
                        timer <= timer + 16'd1;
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

            // Snapshot valid 27-byte frame into 49-byte canonical packet
            if (parsed_valid && !pkt_sending) begin
                pkt_buf[0]  = 8'hA5;
                pkt_buf[1]  = 8'h5A;
                pkt_buf[2]  = 8'h00; // version
                pkt_buf[3]  = 8'h00; // flags
                pkt_buf[4]  = seq_num[7:0];
                pkt_buf[5]  = seq_num[15:8];
                pkt_buf[6]  = seq_num[23:16];
                pkt_buf[7]  = seq_num[31:24];
                pkt_buf[8]  = timestamp_us[7:0];
                pkt_buf[9]  = timestamp_us[15:8];
                pkt_buf[10] = timestamp_us[23:16];
                pkt_buf[11] = timestamp_us[31:24];
                pkt_buf[12] = parsed_status[23:16];
                pkt_buf[13] = parsed_status[15:8];
                pkt_buf[14] = parsed_status[7:0];
                for (ci = 0; ci < 8; ci = ci + 1) begin
                    ch_word = parsed_channels[191 - ci*24 -: 24];
                    ch_sext = {{8{ch_word[23]}}, ch_word};
                    pkt_buf[15 + ci*4 + 0] = ch_sext[7:0];
                    pkt_buf[15 + ci*4 + 1] = ch_sext[15:8];
                    pkt_buf[15 + ci*4 + 2] = ch_sext[23:16];
                    pkt_buf[15 + ci*4 + 3] = ch_sext[31:24];
                end
                crc_acc = 16'hFFFF;
                for (ci = 2; ci < 47; ci = ci + 1) begin
                    crc_acc = crc16_next(crc_acc, pkt_buf[ci]);
                end
                pkt_buf[47] = crc_acc[7:0];
                pkt_buf[48] = crc_acc[15:8];

                seq_num       <= seq_num + 32'd1;
                pkt_sending   <= 1'b1;
                pkt_idx       <= 6'd0;
                led_streaming <= 1'b1;
            end

            // UART 8N1 transmitter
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
                uart_shift <= {2'b11, pkt_buf[pkt_idx]}; // stop bit + 8 data bits
                uart_busy  <= 1'b1;
                uart_bit   <= 4'd0;
                uart_cnt   <= 16'd0;
                uart_tx    <= 1'b0; // start bit driven immediately
                if (pkt_idx == 6'd48) begin
                    pkt_sending <= 1'b0;
                end else begin
                    pkt_idx <= pkt_idx + 6'd1;
                end
            end
        end
    end
endmodule
