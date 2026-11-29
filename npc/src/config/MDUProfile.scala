package ysyx_26030103.config

import _root_.ysyx_26030103.common.{KconfigDefaults => KconfigDefaults}

case class MULShiftAddParams(
    IterBits: Int = KconfigDefaults.MDUMulShiftIterBits,
    Split: Int = KconfigDefaults.MDUMulShiftSplit,
    EarlyOut: Boolean = false
)

case class MULCompressionParams(
    Pipeline: Int = KconfigDefaults.MDUMulPipeline,
    Compressor: MULGPCConfig = MULGPCConfig()
)

case class MULProfile(
    Width: Int = KconfigDefaults.MDUMulWidth,
    Encoding: MULEncoding = MULEncoding.Plain,
    Radix: Int = KconfigDefaults.MDUMulRadix,
    ShiftAdd: MULShiftAddParams =
      MULShiftAddParams(),
    Compression: MULCompressionParams =
      MULCompressionParams()
)

case class DIVParams(
    Radix: Int = KconfigDefaults.MDUDivRestoringRadix,
    IterBits: Int = KconfigDefaults.MDUDivRestoringIterBits,
    EarlyOut: Boolean = false
)

case class DIVProfile(
    Restoring: DIVParams = DIVParams(
      KconfigDefaults.MDUDivRestoringRadix,
      KconfigDefaults.MDUDivRestoringIterBits
    ),
    NonRestoring: DIVParams = DIVParams(
      KconfigDefaults.MDUDivNonRestoringRadix,
      KconfigDefaults.MDUDivNonRestoringIterBits
    ),
    SRT: DIVParams = DIVParams(
      KconfigDefaults.MDUDivSRTRadix,
      KconfigDefaults.MDUDivSRTIterBits
    )
) {
  def For(impl: DIVImpl): DIVParams = impl match {
    case DIVImpl.Restoring    => Restoring
    case DIVImpl.NonRestoring => NonRestoring
    case DIVImpl.SRT          => SRT
  }
}

case class RocketMDUParams(
    MULUnroll: Int = KconfigDefaults.MDURocketMulUnroll,
    DIVUnroll: Int = KconfigDefaults.MDURocketDivUnroll,
    MULEarlyOut: Boolean = false,
    DIVEarlyOut: Boolean = false,
    DIVEarlyOutGranularity: Int =
      KconfigDefaults.MDURocketDivEarlyOutGranularity
)

case class MDUProfile(
    MUL: MULProfile = MULProfile(),
    DIV: DIVProfile = DIVProfile(),
    Rocket: RocketMDUParams = RocketMDUParams()
)
