`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company:
// Engineer:
//
// Create Date: 07/29/2026 12:03:43 PM
// Design Name:
// Module Name: absdiff_threshold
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


module absdiff_threshold (
    input  wire [7:0] current_pixel,
    input  wire [7:0] previous_pixel,
    input  wire [7:0] threshold,

    output wire [7:0] difference,
    output wire       motion
);

    assign difference =
        (current_pixel >= previous_pixel)
        ? (current_pixel - previous_pixel)
        : (previous_pixel - current_pixel);

    assign motion = (difference >= threshold);

endmodule
