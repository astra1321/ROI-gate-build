`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company:
// Engineer:
//
// Create Date: 07/29/2026 03:40:19 PM
// Design Name:
// Module Name: tb_axis_absdiff_threshold
// Project Name:
// Target Devices:
// Tool Versions:
// Description:
//
// Dependencies:
//
// Revision:
// Revision 0.01 - File Created
// Additional Comments:
//
//////////////////////////////////////////////////////////////////////////////////


module tb_axis_absdiff_threshold;

    logic        aclk;
    logic        aresetn;
    logic [7:0]  threshold;

    logic [31:0] s_axis_tdata;
    logic [3:0]  s_axis_tkeep;
    logic        s_axis_tlast;
    logic        s_axis_tvalid;
    wire         s_axis_tready;

    wire [31:0]  m_axis_tdata;
    wire [3:0]   m_axis_tkeep;
    wire         m_axis_tlast;
    wire         m_axis_tvalid;
    logic        m_axis_tready;

    integer error_count;

    axis_absdiff_threshold dut (
        .aclk          (aclk),
        .aresetn       (aresetn),
        .threshold     (threshold),

        .s_axis_tdata  (s_axis_tdata),
        .s_axis_tkeep  (s_axis_tkeep),
        .s_axis_tlast  (s_axis_tlast),
        .s_axis_tvalid (s_axis_tvalid),
        .s_axis_tready (s_axis_tready),

        .m_axis_tdata  (m_axis_tdata),
        .m_axis_tkeep  (m_axis_tkeep),
        .m_axis_tlast  (m_axis_tlast),
        .m_axis_tvalid (m_axis_tvalid),
        .m_axis_tready (m_axis_tready)
    );

    /*
     * 100 MHz clock
     */
    initial begin
        aclk = 1'b0;
        forever #5 aclk = ~aclk;
    end

    /*
     * 정상적인 AXI 전송 1건을 수행하고 결과를 검사한다.
     */
    task automatic send_and_check(
        input logic [7:0] current_value,
        input logic [7:0] previous_value,
        input logic [7:0] threshold_value,
        input logic [7:0] expected_difference,
        input logic       expected_motion,
        input logic       expected_last
    );
        begin
            @(negedge aclk);

            while (!s_axis_tready)
                @(negedge aclk);

            threshold = threshold_value;

            /*
             * TDATA[7:0]   = current
             * TDATA[15:8]  = previous
             * TDATA[31:16] = reserved
             */
            s_axis_tdata = {
                16'd0,
                previous_value,
                current_value
            };

            s_axis_tkeep  = 4'hF;
            s_axis_tlast  = expected_last;
            s_axis_tvalid = 1'b1;

            /*
             * 입력 handshake
             */
            @(posedge aclk);

            /*
             * Wrapper 출력은 1단 레지스터를 통과한다.
             */
            @(negedge aclk);

            s_axis_tvalid = 1'b0;
            s_axis_tlast  = 1'b0;

            if (!m_axis_tvalid) begin
                $display(
                    "FAIL: M_AXIS_TVALID is not asserted"
                );

                error_count = error_count + 1;
            end
            else if (m_axis_tdata[7:0] !== expected_difference) begin
                $display(
                    "FAIL: current=%0d previous=%0d threshold=%0d expected_diff=%0d actual_diff=%0d",
                    current_value,
                    previous_value,
                    threshold_value,
                    expected_difference,
                    m_axis_tdata[7:0]
                );

                error_count = error_count + 1;
            end
            else if (m_axis_tdata[8] !== expected_motion) begin
                $display(
                    "FAIL: current=%0d previous=%0d threshold=%0d expected_motion=%0d actual_motion=%0d",
                    current_value,
                    previous_value,
                    threshold_value,
                    expected_motion,
                    m_axis_tdata[8]
                );

                error_count = error_count + 1;
            end
            else if (m_axis_tdata[31:9] !== 23'd0) begin
                $display(
                    "FAIL: reserved output bits are not zero"
                );

                error_count = error_count + 1;
            end
            else if (m_axis_tkeep !== 4'hF) begin
                $display(
                    "FAIL: expected_tkeep=0xF actual_tkeep=0x%0h",
                    m_axis_tkeep
                );

                error_count = error_count + 1;
            end
            else if (m_axis_tlast !== expected_last) begin
                $display(
                    "FAIL: expected_tlast=%0d actual_tlast=%0d",
                    expected_last,
                    m_axis_tlast
                );

                error_count = error_count + 1;
            end
            else begin
                $display(
                    "PASS: current=%0d previous=%0d threshold=%0d difference=%0d motion=%0d last=%0d",
                    current_value,
                    previous_value,
                    threshold_value,
                    m_axis_tdata[7:0],
                    m_axis_tdata[8],
                    m_axis_tlast
                );
            end
        end
    endtask

    /*
     * M_AXIS_TREADY가 0일 때 출력 데이터가 유지되는지 검사한다.
     */
    task automatic check_backpressure;
        logic [31:0] held_data;
        logic [3:0]  held_keep;
        logic        held_last;

        begin
            /*
             * 이전 출력이 소비될 시간을 확보한다.
             */
            @(negedge aclk);

            m_axis_tready = 1'b0;
            threshold     = 8'd50;

            /*
             * current=200, previous=100
             * difference=100, motion=1
             */
            s_axis_tdata  = {16'd0, 8'd100, 8'd200};
            s_axis_tkeep  = 4'hF;
            s_axis_tlast  = 1'b1;
            s_axis_tvalid = 1'b1;

            /*
             * 입력 handshake
             */
            @(posedge aclk);

            @(negedge aclk);

            s_axis_tvalid = 1'b0;
            s_axis_tlast  = 1'b0;

            held_data = m_axis_tdata;
            held_keep = m_axis_tkeep;
            held_last = m_axis_tlast;

            if (!m_axis_tvalid) begin
                $display(
                    "FAIL: backpressure output is not valid"
                );

                error_count = error_count + 1;
            end

            /*
             * TREADY=0인 동안 3클록 유지
             */
            repeat (3) begin
                @(posedge aclk);
                @(negedge aclk);

                if (!m_axis_tvalid) begin
                    $display(
                        "FAIL: TVALID cleared during backpressure"
                    );

                    error_count = error_count + 1;
                end

                if (m_axis_tdata !== held_data) begin
                    $display(
                        "FAIL: TDATA changed during backpressure"
                    );

                    error_count = error_count + 1;
                end

                if (m_axis_tkeep !== held_keep) begin
                    $display(
                        "FAIL: TKEEP changed during backpressure"
                    );

                    error_count = error_count + 1;
                end

                if (m_axis_tlast !== held_last) begin
                    $display(
                        "FAIL: TLAST changed during backpressure"
                    );

                    error_count = error_count + 1;
                end
            end

            /*
             * 출력 전송을 허용한다.
             */
            m_axis_tready = 1'b1;

            @(posedge aclk);
            @(negedge aclk);

            if (m_axis_tvalid) begin
                $display(
                    "FAIL: TVALID did not clear after output transfer"
                );

                error_count = error_count + 1;
            end
            else begin
                $display(
                    "PASS: AXI backpressure test"
                );
            end
        end
    endtask

    initial begin
        aresetn       = 1'b0;
        threshold     = 8'd0;

        s_axis_tdata  = 32'd0;
        s_axis_tkeep  = 4'd0;
        s_axis_tlast  = 1'b0;
        s_axis_tvalid = 1'b0;

        m_axis_tready = 1'b1;

        error_count = 0;

        /*
         * Reset 유지
         */
        repeat (4)
            @(posedge aclk);

        @(negedge aclk);
        aresetn = 1'b1;

        /*
         * 정상 연산 테스트
         */
        send_and_check(
            8'd100, 8'd70, 8'd20,
            8'd30, 1'b1, 1'b0
        );

        send_and_check(
            8'd70, 8'd100, 8'd20,
            8'd30, 1'b1, 1'b0
        );

        /*
         * difference == threshold
         */
        send_and_check(
            8'd100, 8'd70, 8'd30,
            8'd30, 1'b1, 1'b0
        );

        /*
         * difference < threshold
         */
        send_and_check(
            8'd100, 8'd70, 8'd31,
            8'd30, 1'b0, 1'b0
        );

        /*
         * difference == 0
         */
        send_and_check(
            8'd50, 8'd50, 8'd20,
            8'd0, 1'b0, 1'b1
        );

        /*
         * 최대 차이
         */
        send_and_check(
            8'd255, 8'd0, 8'd255,
            8'd255, 1'b1, 1'b1
        );

        /*
         * AXI Backpressure 검사
         */
        check_backpressure();

        if (error_count == 0) begin
            $display(
                "AXIS_ABSDIFF_THRESHOLD_TEST: PASS"
            );
        end
        else begin
            $display(
                "AXIS_ABSDIFF_THRESHOLD_TEST: FAIL (%0d errors)",
                error_count
            );
        end

        $finish;
    end

endmodule
