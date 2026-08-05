`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company:
// Engineer:
//
// Create Date: 07/29/2026 03:35:44 PM
// Design Name:
// Module Name: axis_absdiff_threshold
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


module axis_absdiff_threshold (
    /*
     * AXI4-Stream clock/reset
     */
    (* X_INTERFACE_PARAMETER =
       "XIL_INTERFACENAME aclk, ASSOCIATED_BUSIF S_AXIS:M_AXIS, ASSOCIATED_RESET aresetn, FREQ_HZ 100000000" *)
    (* X_INTERFACE_INFO =
       "xilinx.com:signal:clock:1.0 aclk CLK" *)
    input  wire        aclk,

    (* X_INTERFACE_PARAMETER =
       "XIL_INTERFACENAME aresetn, POLARITY ACTIVE_LOW" *)
    (* X_INTERFACE_INFO =
       "xilinx.com:signal:reset:1.0 aresetn RST" *)
    input  wire        aresetn,

    /*
     * Threshold 설정
     * 첫 검증에서는 Block Design의 xlconstant에 연결한다.
     */
    input  wire [7:0]  threshold,

    /*
     * AXI4-Stream Slave
     *
     * TDATA[7:0]  = current_pixel
     * TDATA[15:8] = previous_pixel
     */
    (* X_INTERFACE_PARAMETER =
       "XIL_INTERFACENAME S_AXIS, TDATA_NUM_BYTES 4, HAS_TKEEP 1, HAS_TLAST 1" *)
    (* X_INTERFACE_INFO =
       "xilinx.com:interface:axis:1.0 S_AXIS TDATA" *)
    input  wire [31:0] s_axis_tdata,

    (* X_INTERFACE_INFO =
       "xilinx.com:interface:axis:1.0 S_AXIS TKEEP" *)
    input  wire [3:0]  s_axis_tkeep,

    (* X_INTERFACE_INFO =
       "xilinx.com:interface:axis:1.0 S_AXIS TLAST" *)
    input  wire        s_axis_tlast,

    (* X_INTERFACE_INFO =
       "xilinx.com:interface:axis:1.0 S_AXIS TVALID" *)
    input  wire        s_axis_tvalid,

    (* X_INTERFACE_INFO =
       "xilinx.com:interface:axis:1.0 S_AXIS TREADY" *)
    output wire        s_axis_tready,

    /*
     * AXI4-Stream Master
     *
     * TDATA[7:0] = difference
     * TDATA[8]   = motion
     */
    (* X_INTERFACE_PARAMETER =
       "XIL_INTERFACENAME M_AXIS, TDATA_NUM_BYTES 4, HAS_TKEEP 1, HAS_TLAST 1" *)
    (* X_INTERFACE_INFO =
       "xilinx.com:interface:axis:1.0 M_AXIS TDATA" *)
    output wire [31:0] m_axis_tdata,

    (* X_INTERFACE_INFO =
       "xilinx.com:interface:axis:1.0 M_AXIS TKEEP" *)
    output wire [3:0]  m_axis_tkeep,

    (* X_INTERFACE_INFO =
       "xilinx.com:interface:axis:1.0 M_AXIS TLAST" *)
    output wire        m_axis_tlast,

    (* X_INTERFACE_INFO =
       "xilinx.com:interface:axis:1.0 M_AXIS TVALID" *)
    output wire        m_axis_tvalid,

    (* X_INTERFACE_INFO =
       "xilinx.com:interface:axis:1.0 M_AXIS TREADY" *)
    input  wire        m_axis_tready
);

    wire [7:0] current_pixel;
    wire [7:0] previous_pixel;
    wire [7:0] difference_comb;
    wire       motion_comb;

    reg [31:0] m_axis_tdata_reg;
    reg [3:0]  m_axis_tkeep_reg;
    reg        m_axis_tlast_reg;
    reg        m_axis_tvalid_reg;

    assign current_pixel  = s_axis_tdata[7:0];
    assign previous_pixel = s_axis_tdata[15:8];

    /*
     * 기존에 시뮬레이션한 벤더 독립 AbsDiff 코어
     */
    absdiff_threshold u_absdiff_threshold (
        .current_pixel  (current_pixel),
        .previous_pixel (previous_pixel),
        .threshold      (threshold),
        .difference     (difference_comb),
        .motion         (motion_comb)
    );

    /*
     * 출력 레지스터가 비어 있거나,
     * 다음 블록이 현재 출력을 가져가는 경우 새 입력을 받을 수 있다.
     */
    assign s_axis_tready =
        (~m_axis_tvalid_reg) | m_axis_tready;

    assign m_axis_tdata  = m_axis_tdata_reg;
    assign m_axis_tkeep  = m_axis_tkeep_reg;
    assign m_axis_tlast  = m_axis_tlast_reg;
    assign m_axis_tvalid = m_axis_tvalid_reg;

    /*
     * 1-stage AXI4-Stream register
     * Backpressure 상황에서는 출력값을 그대로 유지한다.
     */
    always @(posedge aclk) begin
        if (!aresetn) begin
            m_axis_tdata_reg  <= 32'd0;
            m_axis_tkeep_reg  <= 4'd0;
            m_axis_tlast_reg  <= 1'b0;
            m_axis_tvalid_reg <= 1'b0;
        end
        else if (s_axis_tready) begin
            m_axis_tvalid_reg <= s_axis_tvalid;

            if (s_axis_tvalid) begin
                m_axis_tdata_reg <= {
                    23'd0,
                    motion_comb,
                    difference_comb
                };

                m_axis_tkeep_reg <= s_axis_tkeep;
                m_axis_tlast_reg <= s_axis_tlast;
            end
        end
    end

endmodule
