using System.Text;

namespace ST.STM32.STM32H7;

internal static class FlatFileBatchPublisher
{
    internal static void Publish(string directory, params (string Name, string Content)[] files)
    {
        if (files.Length == 0 || files.Select(file => file.Name).Distinct(StringComparer.OrdinalIgnoreCase).Count() != files.Length ||
            files.Any(file => string.IsNullOrWhiteSpace(file.Name) ||
                Path.GetFileName(file.Name) != file.Name || file.Name is "." or ".."))
            throw new ArgumentException("OSCFG_ARGUMENT: invalid batch filename");

        Directory.CreateDirectory(directory);
        var stage = Path.Combine(directory, ".stm32h7-publish-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(stage);
        var backedUp = new List<int>(files.Length);
        var published = new List<int>(files.Length);
        var keepStage = false;
        try
        {
            for (var i = 0; i < files.Length; i++)
                File.WriteAllText(Path.Combine(stage, $"new-{i}.tmp"), files[i].Content,
                    new UTF8Encoding(false));
            for (var i = 0; i < files.Length; i++)
            {
                var target = Path.Combine(directory, files[i].Name);
                if (!File.Exists(target)) continue;
                File.Move(target, Path.Combine(stage, $"old-{i}.bak"));
                backedUp.Add(i);
            }
            for (var i = 0; i < files.Length; i++)
            {
                File.Move(Path.Combine(stage, $"new-{i}.tmp"),
                    Path.Combine(directory, files[i].Name));
                published.Add(i);
            }
        }
        catch (Exception error) when (error is IOException or UnauthorizedAccessException)
        {
            var rollbackErrors = new List<Exception>();
            foreach (var i in published.AsEnumerable().Reverse())
                try { File.Delete(Path.Combine(directory, files[i].Name)); }
                catch (Exception restoreError) when (restoreError is IOException or UnauthorizedAccessException)
                { rollbackErrors.Add(restoreError); }
            foreach (var i in backedUp.AsEnumerable().Reverse())
                try { File.Move(Path.Combine(stage, $"old-{i}.bak"),
                    Path.Combine(directory, files[i].Name)); }
                catch (Exception restoreError) when (restoreError is IOException or UnauthorizedAccessException)
                { rollbackErrors.Add(restoreError); }
            if (rollbackErrors.Count != 0)
            {
                keepStage = true;
                var causes = new List<Exception>(rollbackErrors.Count + 1) { error };
                causes.AddRange(rollbackErrors);
                throw new IOException($"OSCFG_OUTPUT_ROLLBACK: recovery incomplete; retained backups at {stage}",
                    new AggregateException(causes));
            }
            throw new IOException("OSCFG_OUTPUT_COMMIT: batch publish failed; previous batch restored", error);
        }
        finally
        {
            if (!keepStage) Cleanup(stage, files.Length);
        }
    }

    private static void Cleanup(string stage, int count)
    {
        try
        {
            for (var i = 0; i < count; i++)
            {
                File.Delete(Path.Combine(stage, $"new-{i}.tmp"));
                File.Delete(Path.Combine(stage, $"old-{i}.bak"));
            }
            Directory.Delete(stage);
        }
        catch (Exception error) when (error is IOException or UnauthorizedAccessException)
        {
            Console.Error.WriteLine($"OSCFG_OUTPUT_CLEANUP: published batch is complete; remove {stage}: {error.Message}");
        }
    }
}
