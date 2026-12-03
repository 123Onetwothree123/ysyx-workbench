// NPC adapter for PULP ELAU AddC.
// Upstream keeps lau_pkg, PrefixAndOr and AddC in separate SystemVerilog
// files; ElauAdder.scala adds them in dependency order before this adapter.
// This file only maps the integer Kconfig speed selector to lau_pkg::speed_e.
module ysyx_26030103_ElauAdder #(
    parameter int WIDTH = 32,
    parameter int SPEED = 2
) (
    input  logic [WIDTH-1:0] A,
    input  logic [WIDTH-1:0] B,
    input  logic             CI,
    output logic [WIDTH-1:0] S,
    output logic             CO
);
    localparam lau_pkg::speed_e SPEED_E =
        (SPEED == 0) ? lau_pkg::SLOW :
        (SPEED == 1) ? lau_pkg::MEDIUM : lau_pkg::FAST;

    AddC #(
        .width(WIDTH),
        .speed(SPEED_E)
    ) u_addc (
        .A(A),
        .B(B),
        .CI(CI),
        .S(S),
        .CO(CO)
    );
endmodule
