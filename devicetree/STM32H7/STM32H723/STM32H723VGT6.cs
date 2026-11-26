namespace ST.STM32.STM32H7.STM32H723;

public static class STM32H723VGT6
{
    public static PartSelection Chip { get; } = Stm32H723DeviceTree.Package(
        part: nameof(STM32H723VGT6),
        package: "LQFP100",
        xml: "STM32H723VGTx.xml",
        sha256: "601987014A6E79245C9C6CA8F34B280935E20D1FE25BFBE18A9AD1A1FCD51116",
        nuttxPart: "STM32H723VG",
        flashBytes: 1024 * 1024);
}
