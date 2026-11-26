using ST.STM32.STM32H7.Codegen;

try
{
    if ((args.Length != 3 && args.Length != 5) || args[0] != "generate" || args[1] != "--compiler" ||
        (args.Length == 5 && args[3] != "--part"))
    {
        Console.Error.WriteLine("usage: dotnet run --project host/tools -- generate --compiler arm-none-eabi-gcc [--part STM32H7xx_PART]");
        return 5;
    }
    var module = Path.GetFullPath(Path.Combine(AppContext.BaseDirectory,
        "..", "..", "..", "..", ".."));
    var host = Path.Combine(module, "host");
    string partDefine = args.Length == 5 ? args[4] : Stm32HalInitGenerator.DefaultPartDefine(module);
    var hal = Stm32HalInitGenerator.Generate(module, args[2], partDefine);
    Directory.CreateDirectory(host);
    string target = Path.Combine(host, "GeneratedHal.g.cs");
    string temp = target + "." + Guid.NewGuid().ToString("N") + ".tmp";
    try
    {
        File.WriteAllText(temp, hal, new System.Text.UTF8Encoding(false));
        File.Move(temp, target, overwrite: true);
    }
    finally
    {
        if (File.Exists(temp)) File.Delete(temp);
    }
    Console.WriteLine(target);
    return 0;
}
catch (Exception error) when (error is IOException or InvalidDataException or
    System.ComponentModel.Win32Exception or UnauthorizedAccessException or KeyNotFoundException)
{
    Console.Error.WriteLine(error.Message);
    return 3;
}
