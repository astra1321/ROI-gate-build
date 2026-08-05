`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company:
// Engineer:
//
// Create Date: 07/29/2026 02:05:33 PM
// Design Name:
// Module Name: tb_absdiff_threshold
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

module tb_absdiff_threshold;

    logic [7:0] current_pixel;
    logic [7:0] previous_pixel;
    logic [7:0] threshold;

    wire [7:0] difference;
    wire       motion;

    integer error_count;

    absdiff_threshold dut (
        .current_pixel  (current_pixel),
        .previous_pixel (previous_pixel),
        .threshold      (threshold),
        .difference     (difference),
        .motion         (motion)
    );

    task automatic check_result(
        input logic [7:0] test_current,
        input logic [7:0] test_previous,
        input logic [7:0] test_threshold,
        input logic [7:0] expected_difference,
        input logic       expected_motion
    );
    begin
        current_pixel  = test_current;
        previous_pixel = test_previous;
        threshold      = test_threshold;

        #1;

        if ((difference !== expected_difference) ||
            (motion !== expected_motion)) begin

            $display(
                "FAIL: current=%0d previous=%0d threshold=%0d difference=%0d expected_diff=%0d motion=%0d expected_motion=%0d",
                current_pixel,
                previous_pixel,
                threshold,
                difference,
                expected_difference,
                motion,
                expected_motion
            );

            error_count = error_count + 1;
        end
        else begin
            $display(
                "PASS: current=%0d previous=%0d threshold=%0d difference=%0d motion=%0d",
                current_pixel,
                previous_pixel,
                threshold,
                difference,
                motion
            );
        end
    end
    endtask

    initial begin
        error_count = 0;

        check_result(8'd100, 8'd70,  8'd20,  8'd30,  1'b1);
        check_result(8'd70,  8'd100, 8'd20,  8'd30,  1'b1);
        check_result(8'd100, 8'd70,  8'd30,  8'd30,  1'b1);
        check_result(8'd100, 8'd70,  8'd31,  8'd30,  1'b0);
        check_result(8'd50,  8'd50,  8'd20,  8'd0,   1'b0);
        check_result(8'd255, 8'd0,   8'd255, 8'd255, 1'b1);

        if (error_count == 0)
            $display("ABS_DIFF_THRESHOLD_TEST: PASS");
        else
            $fatal(1, "ABS_DIFF_THRESHOLD_TEST: FAIL (%0d errors)",
                   error_count);

        $finish;
    end

endmodule
