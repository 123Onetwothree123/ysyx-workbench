package ysyx_26030103.cache

import chisel3._
import chisel3.util._
import chisel3.simulator.scalatest.ChiselSim
import org.scalatest.flatspec.AnyFlatSpec
import org.scalatest.matchers.should.Matchers

/** ICache/DCache 共享 drain/error/RLAST 判定的纯组合回归。 */
class ysyx_26030103_CacheControlTest
    extends AnyFlatSpec with Matchers with ChiselSim {

  private class ControlHarness extends Module {
    val io = IO(new Bundle {
      val timer = Input(UInt(10.W))
      val valid = Input(Bool())
      val last = Input(Bool())
      val MustBeLast = Input(Bool())
      val response = Input(UInt(2.W))
      val timeout = Output(Bool())
      val RetryQuiet = Output(Bool())
      val ReadLast = Output(Bool())
      val MissingLast = Output(Bool())
      val EarlyLast = Output(Bool())
      val BeatError = Output(Bool())
      val FaultResponse = Output(UInt(2.W))
    })

    io.timeout := ysyx_26030103_CacheControl.DrainTimedOut(io.timer, 255)
    io.RetryQuiet := ysyx_26030103_CacheControl.DrainRetryQuiet(
      io.timer, 255, io.valid)
    io.ReadLast := ysyx_26030103_CacheControl.ReadLastBeat(
      io.valid, io.last)
    io.MissingLast := ysyx_26030103_CacheControl.MissingLast(
      io.valid, io.last, io.MustBeLast)
    io.EarlyLast := ysyx_26030103_CacheControl.EarlyLast(
      io.last, io.MustBeLast)
    io.BeatError := ysyx_26030103_CacheControl.BeatError(io.response)
    io.FaultResponse := ysyx_26030103_CacheControl.FaultResponse(
      io.response =/= 0.U, io.response)
  }

  "CacheControl" should "在阈值拍报告超时，且只在通道安静时重试" in {
    simulate(new ControlHarness) { dut =>
      dut.io.timer.poke(254.U)
      dut.io.valid.poke(false.B)
      dut.io.timeout.peek().litValue.toInt shouldBe 0
      dut.io.RetryQuiet.peek().litValue.toInt shouldBe 0

      dut.io.timer.poke(255.U)
      dut.io.timeout.peek().litValue.toInt shouldBe 1
      dut.io.RetryQuiet.peek().litValue.toInt shouldBe 1

      dut.io.valid.poke(true.B)
      dut.io.RetryQuiet.peek().litValue.toInt shouldBe 0
    }
  }

  it should "区分正常 RLAST、缺失 RLAST 和提前 RLAST" in {
    simulate(new ControlHarness) { dut =>
      dut.io.valid.poke(true.B)
      dut.io.last.poke(true.B)
      dut.io.MustBeLast.poke(true.B)
      dut.io.ReadLast.peek().litValue.toInt shouldBe 1
      dut.io.MissingLast.peek().litValue.toInt shouldBe 0
      dut.io.EarlyLast.peek().litValue.toInt shouldBe 0

      dut.io.last.poke(false.B)
      dut.io.MissingLast.peek().litValue.toInt shouldBe 1
      dut.io.EarlyLast.peek().litValue.toInt shouldBe 0

      dut.io.last.poke(true.B)
      dut.io.MustBeLast.poke(false.B)
      dut.io.MissingLast.peek().litValue.toInt shouldBe 0
      dut.io.EarlyLast.peek().litValue.toInt shouldBe 1
    }
  }

  it should "保留 AXI 错误码，缺省回退 SLVERR" in {
    simulate(new ControlHarness) { dut =>
      dut.io.response.poke(0.U)
      dut.io.BeatError.peek().litValue.toInt shouldBe 0
      dut.io.FaultResponse.peek().litValue.toInt shouldBe 2

      dut.io.response.poke(3.U)
      dut.io.BeatError.peek().litValue.toInt shouldBe 1
      dut.io.FaultResponse.peek().litValue.toInt shouldBe 3
    }
  }
}
