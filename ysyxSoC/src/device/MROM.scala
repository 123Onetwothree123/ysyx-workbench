package ysyx

import chisel3._
import chisel3.util._

import freechips.rocketchip.amba.axi4._
import org.chipsalliance.cde.config.Parameters
import freechips.rocketchip.diplomacy._
import freechips.rocketchip.util._

class MROMHelper extends BlackBox with HasBlackBoxInline {
  val io = IO(new Bundle {
    val clock = Input(Clock())
    val raddr = Input(UInt(32.W))
    val ren = Input(Bool())
    val rdata = Output(UInt(32.W))
  })
  setInline("MROMHelper.v",
    """module MROMHelper(
      |  input         clock,
      |  input [31:0] raddr,
      |  input        ren,
      |  output reg [31:0] rdata
      |);
      |import "DPI-C" function void mrom_read(input int raddr, output int rdata);
      |reg [31:0] dpi_data;
      |always @(*) mrom_read(raddr, dpi_data);
      |always @(posedge clock) if (ren) rdata <= dpi_data;
      |endmodule
    """.stripMargin)
}

class AXI4MROM(
    address: Seq[AddressSet]
)(implicit p: Parameters) extends LazyModule {
  // ysyxSoC 固定 RV32：MROM 的 AXI 数据宽度为 32 位。
  val node = AXI4SlaveNode(Seq(AXI4SlavePortParameters(
    Seq(AXI4SlaveParameters(
        address       = address,
        executable    = true,
        supportsWrite = TransferSizes.none,
        supportsRead  = TransferSizes(1, 4 * 16),
        interleavedId = Some(0))
    ),
    beatBytes  = 4)))

  lazy val module = new Impl
  class Impl extends LazyModuleImp(this) {
    val (in, _) = node.in(0)

    val Low = Module(new MROMHelper)

    val stateIdle :: stateLoad :: stateActive :: Nil = Enum(3)
    val state = RegInit(stateIdle)
    val burstLength = RegInit(0.U(8.W))
    val beatCount = RegInit(0.U(8.W))
    val addressReg = RegInit(0.U(32.W))
    val sizeReg = RegInit(2.U(3.W))

    def wordBase(value: UInt): UInt =
      (value >> 2) << 2

    val sizeBytes = 1.U(32.W) << sizeReg
    val alignedNext = (addressReg | (sizeBytes - 1.U)) + 1.U
    val nextAddress =
      Mux(beatCount === 0.U, alignedNext, addressReg + sizeBytes)
    val NextBase = wordBase(nextAddress)

    Low.io.clock := clock
    Low.io.raddr := Mux(in.ar.fire, wordBase(in.ar.bits.addr), NextBase)
    Low.io.ren := in.ar.fire ||
      ((state === stateActive) && in.r.ready && (beatCount =/= burstLength))

    in.ar.ready := state === stateIdle
    when(in.ar.fire) {
      state := stateLoad
      burstLength := in.ar.bits.len
      beatCount := 0.U
      addressReg := in.ar.bits.addr
      sizeReg := in.ar.bits.size
    }
    when(state === stateLoad) {
      state := stateActive
    }

    in.r.bits.data := Low.io.rdata
    in.r.bits.id := RegEnable(in.ar.bits.id, in.ar.fire)
    in.r.bits.resp := 0.U
    in.r.bits.last := (state === stateActive) && (beatCount === burstLength)
    in.r.valid := state === stateActive

    when(in.r.fire) {
      when(beatCount === burstLength) {
        state := stateIdle
      }.otherwise {
        state := stateLoad
        beatCount := beatCount + 1.U
        addressReg := nextAddress
      }
    }

    in.aw.ready := false.B
    in.w.ready := false.B
    in.b.valid := false.B
    assert(!in.ar.valid || in.ar.bits.size <= 2.U,
      "AXI4MROM: read size exceeds 4-byte beat width")
  }
}
