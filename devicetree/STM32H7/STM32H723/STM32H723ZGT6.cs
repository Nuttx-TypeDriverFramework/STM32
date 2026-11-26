namespace ST.STM32.STM32H7.STM32H723;

public static class STM32H723ZGT6
{
    public static PartSelection Chip { get; } = Stm32H723DeviceTree.Package(
        part: nameof(STM32H723ZGT6),
        package: "LQFP144",
        xml: "STM32H723ZGTx.xml",
        sha256: "289DC09CBCD64209D7E3D44D0265057EAEF079AE167724372D3893B3A93B0242",
        nuttxPart: "STM32H723ZG",
        flashBytes: 1024 * 1024);
}
