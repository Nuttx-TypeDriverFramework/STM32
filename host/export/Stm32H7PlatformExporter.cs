using System.Text;
using Nuttx.DeviceTree;

namespace ST.STM32.STM32H7.Host;

public sealed class Stm32H7PlatformExporter : IPlatformExporter
{
    public const string DefaultBoardHeader = Stm32H7ConfigEmitter.FileName;
    public const string SerialBindingName = "st,serial-config-v1";
    public string SerialBinding => SerialBindingName;

    public void WriteNative(string directory, PlatformHardware hardware, bool externalDtb)
    {
        var utf8 = new UTF8Encoding(false);
        File.WriteAllText(Path.Combine(directory, DefaultBoardHeader), BoardHeader(hardware), utf8);
        if (!externalDtb)
            Stm32H7PlatformDescriptionEmitter.Write(directory, hardware);
    }

    public string BoardHeader(PlatformHardware hardware) => Stm32H7ConfigEmitter.Emit(hardware);

    public void WriteNodeDtbBinding(PlatformHardware hardware, IDeviceNode node, Action<string, ReadOnlySpan<byte>> writeProperty)
    {
        if (node is IStm32H7DeviceNode stmNode)
            stmNode.WriteStm32H7DtbBinding(hardware, writeProperty);
    }
}
