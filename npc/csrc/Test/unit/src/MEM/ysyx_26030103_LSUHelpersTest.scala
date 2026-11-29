package ysyx_26030103.mem

import chisel3._
import chisel3.util._
import chisel3.simulator.scalatest.ChiselSim
import org.scalatest.flatspec.AnyFlatSpec
import org.scalatest.matchers.should.Matchers

/** LSU AXI 拍 helper 的纯组合回归。
  *
  * 只验证 helper 的 LEN/SIZE/LAST/WDATA/WSTRB 规则，不替代整核仿真；
  * 单拍路径必须恒为 LAST，两拍路径只在 beat=1 拉高 LAST。
  */
class ysyx_26030103_LSUHelpersTest
    extends AnyFlatSpec with Matchers with ChiselSim {

  private class BeatHarness(BusWide: Boolean) extends Module {
    val io = IO(new Bundle {
      val kind = Input(UInt(2.W)) // 0=read, 1=atomic, 2=store
      val WidthSelect = Input(UInt(2.W))
      val wide = Input(Bool())
      val misaligned = Input(Bool())
      val SegmentWide = Input(Bool())
      val beat = Input(UInt(1.W))
      val address = Input(UInt(32.W))
      val low = Input(UInt(32.W))
      val high = Input(UInt(32.W))
      val LowStrobe = Input(UInt(4.W))
      val length = Output(UInt(8.W))
      val size = Output(UInt(3.W))
      val multi = Output(Bool())
      val last = Output(Bool())
      val data = Output(UInt(64.W))
      val strobe = Output(UInt(8.W))
    })

    private val ReadPlan =
      ysyx_26030103_LSUAXIBeat.Read(io.WidthSelect, io.wide, BusWide)
    private val AtomicPlan =
      ysyx_26030103_LSUAXIBeat.Atomic(io.wide, BusWide)
    private val StorePlan = ysyx_26030103_LSUAXIBeat.Store(
      ysyx_26030103_LSUAXIBeat.WidthSize(io.WidthSelect),
      io.wide,
      BusWide,
      io.misaligned,
      io.SegmentWide
    )

    io.length := MuxLookup(io.kind, ReadPlan.Length)(
      Seq(0.U -> ReadPlan.Length, 1.U -> AtomicPlan.Length, 2.U -> StorePlan.Length))
    io.size := MuxLookup(io.kind, ReadPlan.Size)(
      Seq(0.U -> ReadPlan.Size, 1.U -> AtomicPlan.Size, 2.U -> StorePlan.Size))
    io.multi := MuxLookup(io.kind, ReadPlan.MultiBeat)(
      Seq(0.U -> ReadPlan.MultiBeat, 1.U -> AtomicPlan.MultiBeat,
        2.U -> StorePlan.MultiBeat))
    io.last := MuxLookup(io.kind, ReadPlan.LastBeat(io.beat))(
      Seq(0.U -> ReadPlan.LastBeat(io.beat),
        1.U -> AtomicPlan.LastBeat(io.beat),
        2.U -> StorePlan.LastBeat(io.beat)))
    io.data := ysyx_26030103_LSUAXIBeat.WriteData(
      io.low, io.high, io.address, io.wide, BusWide, io.beat)
    io.strobe := ysyx_26030103_LSUAXIBeat.WriteStrobe(
      io.LowStrobe, io.address, io.wide, BusWide, io.beat)
  }

  private def Idle(dut: BeatHarness): Unit = {
    dut.io.WidthSelect.poke(2.U)
    dut.io.wide.poke(false.B)
    dut.io.misaligned.poke(false.B)
    dut.io.SegmentWide.poke(false.B)
    dut.io.beat.poke(0.U)
    dut.io.address.poke(0x80000000L.U)
    dut.io.low.poke(0x11223344L.U)
    dut.io.high.poke(0x55667788L.U)
    dut.io.LowStrobe.poke("hf".U)
  }

  "LSUAXIBeat" should "把 32 位总线上的 8 字节读拆成两拍" in {
    simulate(new BeatHarness(BusWide = false)) { dut =>
      Idle(dut)
      dut.io.kind.poke(0.U)
      dut.io.WidthSelect.poke(3.U)
      dut.io.wide.poke(true.B)
      dut.io.length.peek().litValue.toInt shouldBe 1
      dut.io.size.peek().litValue.toInt shouldBe 2
      dut.io.multi.peek().litValue.toInt shouldBe 1
      dut.io.last.peek().litValue.toInt shouldBe 0
      dut.io.beat.poke(1.U)
      dut.io.last.peek().litValue.toInt shouldBe 1
    }
  }

  it should "让单拍访问的 LAST 恒为真，即使拍计数器有残留" in {
    simulate(new BeatHarness(BusWide = false)) { dut =>
      Idle(dut)
      dut.io.kind.poke(2.U) // store
      dut.io.WidthSelect.poke(3.U)
      dut.io.wide.poke(true.B)
      dut.io.misaligned.poke(true.B) // 分段写：每段单拍
      dut.io.beat.poke(1.U)
      dut.io.length.peek().litValue.toInt shouldBe 0
      dut.io.size.peek().litValue.toInt shouldBe 2
      dut.io.multi.peek().litValue.toInt shouldBe 0
      dut.io.last.peek().litValue.toInt shouldBe 1
    }
  }

  it should "保持原子 .W 单拍、.D 在 64 位总线上单拍" in {
    simulate(new BeatHarness(BusWide = true)) { dut =>
      Idle(dut)
      dut.io.kind.poke(1.U)
      dut.io.wide.poke(true.B)
      dut.io.length.peek().litValue.toInt shouldBe 0
      dut.io.size.peek().litValue.toInt shouldBe 3
      dut.io.multi.peek().litValue.toInt shouldBe 0
      dut.io.last.peek().litValue.toInt shouldBe 1
    }
  }

  it should "按 beat 放置 32/64 位总线的 WDAT/WSTRB" in {
    simulate(new BeatHarness(BusWide = false)) { dut =>
      Idle(dut)
      dut.io.wide.poke(true.B)
      dut.io.beat.poke(0.U)
      dut.io.data.peek().litValue shouldBe BigInt("11223344", 16)
      dut.io.strobe.peek().litValue shouldBe BigInt("f", 16)
      dut.io.beat.poke(1.U)
      dut.io.data.peek().litValue shouldBe BigInt("55667788", 16)
      dut.io.strobe.peek().litValue shouldBe BigInt("f", 16)
    }
    simulate(new BeatHarness(BusWide = true)) { dut =>
      Idle(dut)
      dut.io.wide.poke(true.B)
      dut.io.beat.poke(0.U)
      dut.io.data.peek().litValue shouldBe BigInt("5566778811223344", 16)
      dut.io.strobe.peek().litValue shouldBe BigInt("ff", 16)
    }
  }

  it should "64 位总线上的 32 位访问按 address[2] 选 lane" in {
    simulate(new BeatHarness(BusWide = true)) { dut =>
      Idle(dut)
      dut.io.kind.poke(2.U)
      dut.io.wide.poke(false.B)
      dut.io.WidthSelect.poke(2.U)
      dut.io.address.poke(0x80000004L.U)
      dut.io.data.peek().litValue shouldBe BigInt("1122334400000000", 16)
      dut.io.strobe.peek().litValue shouldBe BigInt("f0", 16)
    }
  }
}
