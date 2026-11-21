using ST.STM32.STM32H7.Codegen;

if (args.Length != 3 || args[0] != "generate" || args[1] != "--compiler")
{
    Console.Error.WriteLine("usage: dotnet run --project host/tools -- generate --compiler arm-none-eabi-gcc");
    return 5;
}
try
{
    var module = Path.GetFullPath(Path.Combine(AppContext.BaseDirectory,
        "..", "..", "..", "..", ".."));
    var host = Path.Combine(module, "host");
    var hal = Stm32HalInitGenerator.Generate(module, args[2]);
    var parts = Stm32ShapeGenerator.Generate(module);
    ST.STM32.STM32H7.FlatFileBatchPublisher.Publish(host,
        ("GeneratedHal.g.cs", hal), ("GeneratedParts.g.cs", parts));
    Console.WriteLine(Path.Combine(host, "GeneratedHal.g.cs"));
    Console.WriteLine(Path.Combine(host, "GeneratedParts.g.cs"));
    return 0;
}
catch (Exception error) when (error is IOException or InvalidDataException or
    System.ComponentModel.Win32Exception or UnauthorizedAccessException)
{
    Console.Error.WriteLine(error.Message);
    return 3;
}
