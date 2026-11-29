package ysyx_26030103.mem

import chisel3._
import chisel3.util._
import chisel3.simulator.scalatest.ChiselSim
import org.scalatest.flatspec.AnyFlatSpec
import org.scalatest.matchers.should.Matchers

/** LSU 非对齐/跨页分段地址 helper 的纯组合回归。 */
class ysyx_26030103_LSUSegmentTest
    extends AnyFlatSpec with Matchers with ChiselSim {

  private class SegmentHarness extends Module {
    val io = IO(new Bundle {
      val BaseVirtualAddress = Input(UInt(32.W))
      val index = Input(UInt(2.W))
      val BasePhysicalAddress = Input(UInt(32.W))
      val Page1TranslatedAddress = Input(UInt(32.W))
      val Page1Valid = Input(Bool())
      val CrossPage = Input(Bool())
      val SegmentVirtualAddress = Output(UInt(32.W))
      val UsesPage1 = Output(Bool())
      val Page1PhysicalAddress = Output(UInt(32.W))
      val SegmentPhysicalAddress = Output(UInt(32.W))
    })

    io.SegmentVirtualAddress := ysyx_26030103_LSUSegment.SegmentAddress(
      io.BaseVirtualAddress, io.index, 3, 32)
    io.UsesPage1 := ysyx_26030103_LSUSegment.SegmentUsesPage1(
      io.SegmentVirtualAddress, io.BaseVirtualAddress, 32)
    io.Page1PhysicalAddress := ysyx_26030103_LSUSegment.Page1PhysicalAddress(
      io.BasePhysicalAddress, io.Page1TranslatedAddress, io.Page1Valid,
      io.SegmentVirtualAddress, 32)
    io.SegmentPhysicalAddress := ysyx_26030103_LSUSegment.SegmentPhysicalAddress(
      io.BasePhysicalAddress, io.Page1TranslatedAddress, io.Page1Valid,
      io.SegmentVirtualAddress, io.BaseVirtualAddress, io.CrossPage, 32)
  }

  "LSUSegment" should "按粒度块递增段地址并识别第二页" in {
    simulate(new SegmentHarness) { dut =>
      dut.io.BaseVirtualAddress.poke("h80000ffc".U)
      dut.io.index.poke(1.U)
      dut.io.BasePhysicalAddress.poke("h80000ffc".U)
      dut.io.Page1TranslatedAddress.poke("h80123456".U)
      dut.io.Page1Valid.poke(false.B)
      dut.io.CrossPage.poke(true.B)

      dut.io.SegmentVirtualAddress.peek().litValue shouldBe BigInt("80001000", 16)
      dut.io.UsesPage1.peek().litValue.toInt shouldBe 1
      // 无第二页翻译时按连续物理页外推。
      dut.io.Page1PhysicalAddress.peek().litValue shouldBe BigInt("80001000", 16)
      dut.io.SegmentPhysicalAddress.peek().litValue shouldBe BigInt("80001000", 16)
    }
  }

  it should "有第二页翻译时使用翻译后的物理页" in {
    simulate(new SegmentHarness) { dut =>
      dut.io.BaseVirtualAddress.poke("h80000ffc".U)
      dut.io.index.poke(1.U)
      dut.io.BasePhysicalAddress.poke("h80000ffc".U)
      dut.io.Page1TranslatedAddress.poke("h80123456".U)
      dut.io.Page1Valid.poke(true.B)
      dut.io.CrossPage.poke(true.B)

      dut.io.Page1PhysicalAddress.peek().litValue shouldBe BigInt("80123000", 16)
      dut.io.SegmentPhysicalAddress.peek().litValue shouldBe BigInt("80123000", 16)
    }
  }

  it should "不跨页时保持第一页物理偏移" in {
    simulate(new SegmentHarness) { dut =>
      dut.io.BaseVirtualAddress.poke("h80000003".U)
      dut.io.index.poke(0.U)
      dut.io.BasePhysicalAddress.poke("h81234567".U)
      dut.io.Page1TranslatedAddress.poke("h00000000".U)
      dut.io.Page1Valid.poke(false.B)
      dut.io.CrossPage.poke(false.B)

      dut.io.SegmentVirtualAddress.peek().litValue shouldBe BigInt("80000000", 16)
      dut.io.UsesPage1.peek().litValue.toInt shouldBe 0
      dut.io.SegmentPhysicalAddress.peek().litValue shouldBe BigInt("81234000", 16)
    }
  }

  it should "跨页标志为假时即使段地址落到下一页也不选页 1" in {
    simulate(new SegmentHarness) { dut =>
      dut.io.BaseVirtualAddress.poke("h80000ffc".U)
      dut.io.index.poke(1.U)
      dut.io.BasePhysicalAddress.poke("h80000ffc".U)
      dut.io.Page1TranslatedAddress.poke("h80123456".U)
      dut.io.Page1Valid.poke(true.B)
      dut.io.CrossPage.poke(false.B)

      dut.io.SegmentPhysicalAddress.peek().litValue shouldBe BigInt("80000000", 16)
    }
  }
}
