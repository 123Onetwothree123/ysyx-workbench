package ysyx_26030103.exu
import chisel3._
import chisel3.util._
import _root_.ysyx_26030103.common._
import _root_.ysyx_26030103.config._
case class DIVStepResult(Remainder: UInt, Quotient: UInt)
abstract class DIVCoreShell(
    config: NPCConfig = NPCConfig()
) extends DIVCore(config.XLEN)
    with IterativeCore[DIVCoreRequest, DIVCoreResponse] {
  protected val params = config.MDUProfile.DIV.For(config.DIVImpl)
  protected val coreWidth = config.XLEN
  protected val radix = params.Radix
  protected val digitBits = MULBoothConfig.BoothBits(radix)
  protected val iterationsPerCycle = params.IterBits
  protected val cycleDigitBits = digitBits * iterationsPerCycle
  protected val cycleCount = (coreWidth + cycleDigitBits - 1) / cycleDigitBits
  protected val paddedBits = cycleCount * cycleDigitBits
  protected def remainderWidth: Int
  protected def quotientWidth: Int = coreWidth
  protected def divisorWidth: Int = coreWidth
  protected val counterWidth = log2Ceil(cycleCount + 1).max(1)
  protected val divZero = RegInit(false.B)
  protected val remainderReg = RegInit(0.U(remainderWidth.W))
  protected val dividendReg = RegInit(0.U(paddedBits.W))
  protected val divisorReg = RegInit(0.U(divisorWidth.W))
  protected val quotientReg = RegInit(0.U(quotientWidth.W))
  protected val originalDividend = RegInit(0.U(coreWidth.W))
  protected val count = RegInit(0.U(counterWidth.W))
  protected val quotientResult = RegInit(0.U(coreWidth.W))
  protected val remainderResult = RegInit(0.U(coreWidth.W))
  protected val iterationResult = RegInit(0.U(16.W))
  protected val earlyOutResult = RegInit(false.B)
  protected def step(): DIVStepResult
  // 本周期参与迭代的输入是 paddedBits 顶部的 cycleDigitBits 位。
  protected def CurrentInputChunk: UInt =
    dividendReg(paddedBits - 1, paddedBits - cycleDigitBits)
  // 按 Radix 把周期输入拆成 iterationsPerCycle 个 digit，高位在前。
  protected def InputDigitChunk(inputBits: UInt, iteration: Int): UInt = {
    val chunkHigh = cycleDigitBits - iteration * digitBits - 1
    val chunkLow = cycleDigitBits - (iteration + 1) * digitBits
    inputBits(chunkHigh, chunkLow)
  }
  // 无符号除法把本周期产出的 cycleDigitBits 位商追加到商寄存器低位；
  // SRT 的商是有符号累加，不适用。
  protected def AppendQuotientChunk(quotientChunk: UInt): UInt = {
    val quotientChunkWide =
      if (cycleDigitBits >= coreWidth) quotientChunk(coreWidth - 1, 0)
      else Cat(0.U((coreWidth - cycleDigitBits).W), quotientChunk)
    ((quotientReg << cycleDigitBits) | quotientChunkWide)(coreWidth - 1, 0)
  }
  protected def CorrectedQuotient(alignedQuotient: UInt, nextRemainder: UInt): UInt = alignedQuotient
  protected def CorrectedRemainder(nextRemainder: UInt): UInt = nextRemainder
  // 提前结束判据：剩余被除数为 0 且余数为 0。Restoring/NonRestoring
  // 语义一致，默认在基类实现；其他实现可单独覆盖。
  protected def EarlyDone(nextRemainder: UInt, nextDividend: UInt): Bool =
    nextDividend === 0.U && nextRemainder === 0.U
  protected def InitialDivisor: UInt
  override protected def IterativeRequest: DecoupledIO[DIVCoreRequest] = IO.Request
  override protected def IterativeResponse: DecoupledIO[DIVCoreResponse] = IO.Response
  override protected def IterativeFlush: Bool = IO.Flush
  IO.IterationCount := iterationResult
  IO.EarlyOut := earlyOutResult
  IterativeHandshake()
  IO.Response.bits.Quotient := quotientResult
  IO.Response.bits.Remainder := remainderResult
  private val stepResult = step()
  private val nextRemainder = stepResult.Remainder
  private val nextQuotient = stepResult.Quotient
  private val nextDividend = (dividendReg << cycleDigitBits)(paddedBits - 1, 0)
  private val earlyFinish = if (params.EarlyOut) EarlyDone(nextRemainder, nextDividend) else false.B
  private val remainingCycles = (cycleCount - 1).U(counterWidth.W) - count
  private val remainingShift = remainingCycles * cycleDigitBits.U
  private val alignedEarlyQuotient = (nextQuotient << remainingShift)(quotientWidth - 1, 0)
  private val finalQuotient = Mux(earlyFinish, alignedEarlyQuotient, nextQuotient)
  private val lastIteration = count === (cycleCount - 1).U(counterWidth.W)
  RunIterative(
    () => {
      divZero := false.B
      remainderReg := 0.U
      dividendReg := 0.U
      divisorReg := 0.U
      quotientReg := 0.U
      originalDividend := 0.U
      count := 0.U
      quotientResult := 0.U
      remainderResult := 0.U
      iterationResult := 0.U
      earlyOutResult := false.B
    },
    () => {
      divZero := IO.Request.bits.DivisorMagnitude === 0.U
      remainderReg := 0.U
      if (paddedBits == coreWidth) {
        dividendReg := IO.Request.bits.DividendMagnitude
      } else {
        dividendReg := Cat(0.U((paddedBits - coreWidth).W), IO.Request.bits.DividendMagnitude)
      }
      divisorReg := InitialDivisor
      quotientReg := 0.U
      originalDividend := IO.Request.bits.DividendMagnitude
      count := 0.U
      iterationResult := 0.U
      earlyOutResult := false.B
    },
    () => {
      when(divZero) {
        busy := false.B
        resultValid := true.B
        quotientResult := Fill(coreWidth, 1.U)
        remainderResult := originalDividend
        iterationResult := 0.U
        earlyOutResult := false.B
      }.otherwise {
        remainderReg := nextRemainder
        dividendReg := nextDividend
        quotientReg := nextQuotient
        when(lastIteration || earlyFinish) {
          busy := false.B
          resultValid := true.B
          quotientResult := CorrectedQuotient(finalQuotient, nextRemainder)(coreWidth - 1, 0)
          remainderResult := CorrectedRemainder(nextRemainder)(coreWidth - 1, 0)
          iterationResult :=
            ((count + 1.U) * cycleDigitBits.U).pad(16)
          earlyOutResult := earlyFinish
        }.otherwise {
          count := count + 1.U
        }
      }
    }
  )
}
