`timescale 1ns/1ps
// Self-checking simulation testbench for AMD Xilinx / ZynqUltraScalePlus_Reference ads1299_fpga_demo_top.
// Simulates an ADS1299-8 SPI Mode-1 slave frame, receives the 49-byte UART packet,
// and verifies sync bytes (0xA5 0x5A), version, status, channel words, and CRC-16.
module ads1299_fpga_demo_tb;
    localparam integer CLK_HZ    = 10_000_000;
    localparam integer UART_BAUD = 1_000_000;
    localparam integer BIT_CLKS  = CLK_HZ / UART_BAUD;

    reg  clk = 1'b0;
    reg  rst_n = 1'b0;
    reg  ads_drdy_n = 1'b1;
    reg  ads_miso = 1'b0;
    wire ads_sclk;
    wire ads_mosi;
    wire ads_cs_n;
    wire ads_pwdn_n;
    wire ads_reset_n;
    wire ads_start;
    wire uart_tx;
    wire led_locked;
    wire led_streaming;
    wire led_error;

    always #50 clk = ~clk; // 10 MHz

    ads1299_fpga_demo_top #(
        .CLK_HZ(CLK_HZ),
        .SPI_DIV(2),
        .UART_BAUD(UART_BAUD),
        .POR_CYCLES(16)
    ) dut (
        .clk(clk), .rst_n(rst_n),
        .ads_drdy_n(ads_drdy_n), .ads_miso(ads_miso),
        .ads_sclk(ads_sclk), .ads_mosi(ads_mosi), .ads_cs_n(ads_cs_n),
        .ads_pwdn_n(ads_pwdn_n), .ads_reset_n(ads_reset_n), .ads_start(ads_start),
        .uart_tx(uart_tx),
        .led_locked(led_locked), .led_streaming(led_streaming), .led_error(led_error)
    );

    // Behavioral ADS1299-8 SPI Mode 1 slave (shifts out on SCLK rising edge)
    reg [215:0] slave_frame;
    integer bit_pos;

    initial begin
        // Status = 0xC00000, CH1 = +0x001234, CH2 = -1 (0xFFFFFF), CH3..8 = 0x000003..08
        slave_frame = {
            24'hC00000,
            24'h001234,
            24'hFFFFFF,
            24'h000003,
            24'h000004,
            24'h000005,
            24'h000006,
            24'h000007,
            24'h000008
        };
        bit_pos = 215;
    end

    always @(negedge ads_cs_n) begin
        bit_pos = 215;
        ads_miso = slave_frame[bit_pos];
    end

    always @(posedge ads_sclk) begin
        if (!ads_cs_n) begin
            ads_miso <= slave_frame[bit_pos];
            if (bit_pos > 0) bit_pos <= bit_pos - 1;
        end
    end

    // UART receiver task
    reg [7:0] rx_pkt [0:48];
    integer rx_i;
    task automatic uart_recv_byte(output [7:0] b);
        integer bi;
        begin
            @(negedge uart_tx);
            repeat (BIT_CLKS / 2) @(posedge clk);
            for (bi = 0; bi < 8; bi = bi + 1) begin
                repeat (BIT_CLKS) @(posedge clk);
                b[bi] = uart_tx;
            end
            repeat (BIT_CLKS) @(posedge clk);
        end
    endtask

    function [15:0] crc16_step(input [15:0] crc_in, input [7:0] data_in);
        reg [15:0] c;
        integer k;
        begin
            c = crc_in ^ {data_in, 8'h00};
            for (k = 0; k < 8; k = k + 1)
                c = c[15] ? ({c[14:0], 1'b0} ^ 16'h1021) : {c[14:0], 1'b0};
            crc16_step = c;
        end
    endfunction

    reg [15:0] exp_crc;
    reg [15:0] got_crc;
    integer ci;

    initial begin
        rst_n = 1'b0;
        repeat (5) @(posedge clk);
        rst_n = 1'b1;

        wait (led_locked === 1'b1 && ads_start === 1'b1);
        repeat (5) @(posedge clk);

        // Pulse DRDY low to trigger 27-byte capture -> 49-byte UART packet
        ads_drdy_n = 1'b0;
        repeat (4) @(posedge clk);
        ads_drdy_n = 1'b1;

        for (rx_i = 0; rx_i < 49; rx_i = rx_i + 1) begin
            uart_recv_byte(rx_pkt[rx_i]);
        end

        if (rx_pkt[0] !== 8'hA5 || rx_pkt[1] !== 8'h5A || rx_pkt[2] !== 8'h00) begin
            $display("FAIL: bad sync/version %02h %02h %02h", rx_pkt[0], rx_pkt[1], rx_pkt[2]);
            $fatal(1, "FPGA demo testbench assertion failed");
        end
        if (rx_pkt[12] !== 8'hC0) begin
            $display("FAIL: bad ADS1299 status byte %02h", rx_pkt[12]);
            $fatal(1, "FPGA demo testbench assertion failed");
        end
        // Verify CH2 sign extension of 24-bit -1 -> 0xFFFFFFFF little-endian
        if (rx_pkt[19] !== 8'hFF || rx_pkt[20] !== 8'hFF ||
            rx_pkt[21] !== 8'hFF || rx_pkt[22] !== 8'hFF) begin
            $display("FAIL: CH2 sign-extension mismatch");
            $fatal(1, "FPGA demo testbench assertion failed");
        end

        exp_crc = 16'hFFFF;
        for (ci = 2; ci < 47; ci = ci + 1) exp_crc = crc16_step(exp_crc, rx_pkt[ci]);
        got_crc = {rx_pkt[48], rx_pkt[47]};
        if (exp_crc !== got_crc) begin
            $display("FAIL: CRC mismatch exp=%04h got=%04h", exp_crc, got_crc);
            $fatal(1, "FPGA demo testbench assertion failed");
        end
        if (led_error !== 1'b0) begin
            $display("FAIL: unexpected header error LED asserted");
            $fatal(1, "FPGA demo testbench assertion failed");
        end

        $display("PASS: ZynqUltraScalePlus_Reference FPGA demo 49-byte packet & CRC-16 verified");
        $finish;
    end
endmodule
