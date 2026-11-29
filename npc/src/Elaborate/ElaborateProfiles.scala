import _root_.ysyx_26030103.config._
import _root_.ysyx_26030103.common.KconfigDefaults
object ElaborateProfiles {
  private def PickInt(
      config: JsonConfig.Config,
      newPath: String,
      flatKey: String,
      default: Int
  ): Int =
    config.int(newPath, config.int(flatKey, default))

  private def PickBool(
      config: JsonConfig.Config,
      newPath: String,
      flatKey: String,
      default: Boolean
  ): Boolean =
    config.bool(newPath, config.bool(flatKey, default))

  private def PickString(
      config: JsonConfig.Config,
      newPath: String,
      flatKey: String,
      default: String
  ): String =
    config.string(newPath, config.string(flatKey, default))

  private def PickInts(
      config: JsonConfig.Config,
      newPath: String,
      flatKey: String,
      default: Seq[Int]
  ): Seq[Int] =
    config.ints(newPath, config.ints(flatKey, default))

  private def groupEnabled(
      config: JsonConfig.Config,
      name: String
  ): Boolean =
    config.bool(
      "debug.dic_arch_counter_groups." + name.toLowerCase,
      true
    )
  def perfSwitches(
      config: JsonConfig.Config
  ): Map[String, Boolean] =
    PerfDicArchCounterCatalog.PerfDicArchCounterGroups.map {
      case (group, _) => group -> groupEnabled(config, group)
    }.toMap
  def perfCounters(
      config: JsonConfig.Config,
      enabled: Boolean
  ): Set[String] =
    PerfDicArchCounterCatalog.AllPerfDicArchCounters.filter {
      name =>
        enabled && config.bool(
          s"debug.dic_arch_counter_events.$name",
          true
        )
    }
  def fpuProfile(
      config: JsonConfig.Config
  ): FPUProfile =
    FPUProfile(
      Pipeline = config.int("fpu.pipeline", KconfigDefaults.FPUPipeline),
      FMA = config.bool("fpu.fma", true),
      DivSqrt = config.bool("fpu.divsqrt", true),
      Rounding = config.bool("fpu.rounding", true),
      Flags = config.bool("fpu.flags", true),
      HardFloat = HardFloatParams(
        Recode = config.bool("fpu.hardfloat.recode", true),
        DetectTininessBeforeRounding =
          config.bool("fpu.hardfloat.tininess_before_rounding", false)
      ),
      Fudian = FudianParams(
        SharedDivSqrt = config.bool("fpu.fudian.shared_divsqrt", true)
      )
    )
  def aluProfile(
      config: JsonConfig.Config
  ): ALUProfile =
    ALUProfile(
      Adder = ALUAdderImpl.FromString(
        config.string("alu.adder_impl", "native")
      ),
      AdderParams = ALUAdderParams(
        CarrySelectGroup = config.int("alu.carry_select_group", KconfigDefaults.ALUCarrySelectGroup)
      ),
      Elau = ElauParams(
        Speed = ElauSpeed.FromString(
          config.string("alu.elau.speed", "fast")
        )
      )
    )
  private def divParams(
      config: JsonConfig.Config,
      name: String
  ): DIVParams =
    DIVParams(
      Radix = PickInt(
        config,
        s"MDU.div.$name.radix",
        "MDU.div_radix",
        KconfigDefaults.MDUDivRestoringRadix
      ),
      IterBits = PickInt(
        config,
        s"MDU.div.$name.iter_bits",
        "MDU.div_iter_bits",
        KconfigDefaults.MDUDivRestoringIterBits
      ),
      EarlyOut = PickBool(
        config,
        s"MDU.div.$name.early_out",
        "MDU.div_early_out",
        false
      )
    )
  def buildMDUProfile(
      config: JsonConfig.Config
  ): MDUProfile = {
    // MDU.mul_* 是旧扁平键，MDU.mul.* 是新分层键，两者都要保留。
    MDUProfile(
      MUL = MULProfile(
        Width = PickInt(
          config,
          "MDU.mul.width",
          "MDU.mul_width",
          KconfigDefaults.MDUMulWidth
        ),
        Encoding = MULEncoding.FromString(
          PickString(config, "MDU.mul.encoding", "MDU.mul_encoding", "plain")
        ),
        Radix = PickInt(
          config,
          "MDU.mul.radix",
          "MDU.mul_radix",
          KconfigDefaults.MDUMulRadix
        ),
        ShiftAdd = MULShiftAddParams(
          IterBits = PickInt(
            config,
            "MDU.mul.shift_add.iter_bits",
            "MDU.mul_iter_bits",
            KconfigDefaults.MDUMulShiftIterBits
          ),
          Split = PickInt(
            config,
            "MDU.mul.shift_add.split",
            "MDU.mul_split",
            KconfigDefaults.MDUMulShiftSplit
          ),
          EarlyOut = PickBool(
            config,
            "MDU.mul.shift_add.early_out",
            "MDU.mul_early_out",
            false
          )
        ),
        Compression = MULCompressionParams(
          Pipeline = PickInt(
            config,
            "MDU.mul.compression.pipeline",
            "MDU.mul_pipeline",
            KconfigDefaults.MDUMulPipeline
          ),
          Compressor = MULGPCConfig(
            Inputs = PickInt(
              config,
              "MDU.mul.compression.compressor.inputs",
              "MDU.mul_compressor.inputs",
              KconfigDefaults.MDUGpcInputs
            ),
            Outputs = PickInt(
              config,
              "MDU.mul.compression.compressor.outputs",
              "MDU.mul_compressor.outputs",
              KconfigDefaults.MDUGpcOutputs
            ),
            OutputOffsets = PickInts(
              config,
              "MDU.mul.compression.compressor.output_offsets",
              "MDU.mul_compressor.output_offsets",
              KconfigDefaults.MDUGpcOutputOffsets
            ).toIndexedSeq,
            HasCin = PickBool(
              config,
              "MDU.mul.compression.compressor.has_cin",
              "MDU.mul_compressor.has_cin",
              false
            ),
            HasCout = PickBool(
              config,
              "MDU.mul.compression.compressor.has_cout",
              "MDU.mul_compressor.has_cout",
              false
            ),
            CoutOffset = PickInt(
              config,
              "MDU.mul.compression.compressor.cout_offset",
              "MDU.mul_compressor.cout_offset",
              KconfigDefaults.MDUGpcCoutOffset
            ),
            AllowRedundant = PickBool(
              config,
              "MDU.mul.compression.compressor.allow_redundant",
              "MDU.mul_compressor.allow_redundant",
              false
            )
          )
        )
      ),
      DIV = DIVProfile(
        Restoring = divParams(config, "restoring"),
        NonRestoring = divParams(config, "nonrestoring"),
        SRT = divParams(config, "srt")
      ),
      Rocket = RocketMDUParams(
        MULUnroll = config.int("MDU.rocket.mul_unroll", KconfigDefaults.MDURocketMulUnroll),
        DIVUnroll = config.int("MDU.rocket.div_unroll", KconfigDefaults.MDURocketDivUnroll),
        MULEarlyOut = config.bool("MDU.rocket.mul_early_out", false),
        DIVEarlyOut = config.bool("MDU.rocket.div_early_out", false),
        DIVEarlyOutGranularity =
          config.int("MDU.rocket.div_early_out_granularity", KconfigDefaults.MDURocketDivEarlyOutGranularity)
      )
    )
  }
  def buildMMUProfile(
      config: JsonConfig.Config,
      xlen: Int
  ): MMUProfile =
    MMUProfile.fromEnv(key => config.flat.get(key), xlen)
}
