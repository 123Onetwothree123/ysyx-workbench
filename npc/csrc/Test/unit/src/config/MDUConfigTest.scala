package ysyx_26030103.config

import org.scalatest.flatspec.AnyFlatSpec
import org.scalatest.matchers.should.Matchers

class MDUConfigTest extends AnyFlatSpec with Matchers {
  "NPCConfig" should "default to the standard MDU backend" in {
    val config = NPCConfig()
    config.MDUImpl should be(MDUImpl.Standard)
    config.MULImpl should be(MULImpl.ShiftAdd)
    config.DIVImpl should be(DIVImpl.Restoring)
    config.MDUProfile.MUL.Width should be(32)
    config.MDUProfile.MUL.ShiftAdd.IterBits should be(1)
    config.MDUProfile.DIV.For(config.DIVImpl).Radix should be(2)
  }

  it should "keep MUL and DIV backend parameters independent" in {
    val profile = MDUProfile(
      MUL = MULProfile(
        Width = 64,
        Encoding = MULEncoding.Booth,
        Radix = 8,
        ShiftAdd = MULShiftAddParams(
          IterBits = 4,
          Split = 2,
          EarlyOut = true
        ),
        Compression = MULCompressionParams(Pipeline = 2)
      ),
      DIV = DIVProfile(
        Restoring = DIVParams(2, 1, false),
        NonRestoring = DIVParams(4, 2, true),
        SRT = DIVParams(8, 3, true)
      )
    )
    val config = NPCConfig(
      UseM = true,
      MULImpl = MULImpl.ShiftAdd,
      DIVImpl = DIVImpl.SRT,
      MDUProfile = profile
    )
    config.MDUProfile.MUL.Width should be(64)
    config.MDUProfile.MUL.Encoding should be(MULEncoding.Booth)
    config.MDUProfile.MUL.ShiftAdd.Split should be(2)
    config.MDUProfile.DIV.For(DIVImpl.Restoring).Radix should be(2)
    config.MDUProfile.DIV.For(DIVImpl.NonRestoring).Radix should be(4)
    config.MDUProfile.DIV.For(DIVImpl.SRT).Radix should be(8)
    config.MDUProfile.DIV.For(config.DIVImpl).IterBits should be(3)
  }

  it should "reject the reserved external MDU backend" in {
    val error = intercept[IllegalArgumentException] {
      NPCConfig(
        UseM = true,
        MDUImpl = MDUImpl.External
      )
    }
    error.getMessage should include("external")
  }

  it should "reject invalid MUL and DIV key parameters" in {
    val mulError = intercept[IllegalArgumentException] {
      NPCConfig(
        UseM = true,
        MDUProfile = MDUProfile(
          MUL = MULProfile(
            ShiftAdd = MULShiftAddParams(IterBits = 9)
          )
        )
      )
    }
    mulError.getMessage should include("MULIterBits")

    val divError = intercept[IllegalArgumentException] {
      NPCConfig(
        UseM = true,
        MDUProfile = MDUProfile(
          DIV = DIVProfile(
            SRT = DIVParams(Radix = 3)
          )
        )
      )
    }
    divError.getMessage should include("DIVRadix")
  }
}
