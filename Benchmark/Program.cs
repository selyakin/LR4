using System.Diagnostics;
using System.Globalization;
using BenchmarkDotNet.Attributes;
using BenchmarkDotNet.Running;

public enum Language { CPP, Go }
public enum Primitive { Mutex, Semaphore, SpinLock, Monitor, Barrier, SpinWait }

public static class Program
{
    static int Main(string[] args)
    {
        if (args.Length != 3 || !int.TryParse(args[0], out int threads) ||
            !int.TryParse(args[1], out int iterations) || !int.TryParse(args[2], out int rounds) ||
            threads is < 1 or > 256 || iterations < 1 || rounds < 1 ||
            (long)threads * iterations > 100_000_000)
        {
            Console.Error.WriteLine("Нужны 1–256 участников, положительные числа символов и фаз, до 100 млн символов суммарно.");
            return 1;
        }

        Worker.Arguments = $"{threads} {iterations} {rounds}";
        Worker.DirectoryPath = Path.GetFullPath("workers");
        Console.WriteLine($"Участников: {threads}, символов на участника: {iterations}, фаз барьера: {rounds}");
        Console.WriteLine("Stopwatch. Медианы пяти измерений, мс");
        Console.WriteLine("Язык  Примитив       Stopwatch   Внутреннее время");
        using (var csv = new StreamWriter("stopwatch.csv"))
        {
            csv.WriteLine("language,primitive,threads,iterations,rounds,run,stopwatch_ms,native_ms");
            foreach (var language in Enum.GetValues<Language>())
            {
                using var worker = new Worker(language);
                foreach (var primitive in Enum.GetValues<Primitive>())
                {
                    string name = primitive.ToString();
                    worker.Run(name); // Прогрев.
                    double[] outer = new double[5], inner = new double[5];
                    var watch = new Stopwatch();
                    for (int i = 0; i < 5; i++)
                    {
                        watch.Restart();
                        inner[i] = worker.Run(name);
                        watch.Stop();
                        outer[i] = watch.Elapsed.TotalMilliseconds;
                        csv.WriteLine(FormattableString.Invariant(
                            $"{language},{name},{threads},{iterations},{rounds},{i+1},{outer[i]:F6},{inner[i]:F6}"));
                    }
                    Array.Sort(outer);
                    Array.Sort(inner);
                    Console.WriteLine($"{language,-5} {name,-12} {outer[2],11:F6} {inner[2],17:F6}");
                }
            }
        }

        var summary = BenchmarkRunner.Run<Task1Bench>();
        return summary.Reports.Length == 12 && summary.Reports.All(r => r.Success && r.ResultStatistics != null) ? 0 : 2;
    }
}

// На протяжении серии процесс остаётся запущенным. Время его старта не измеряется.
public sealed class Worker : IDisposable
{
    public static string DirectoryPath;
    public static string Arguments;
    private readonly Process process;

    public Worker(Language language)
    {
        var info = new ProcessStartInfo(Path.Combine(DirectoryPath, language.ToString()), Arguments)
        {
            UseShellExecute = false,
            RedirectStandardInput = true,
            RedirectStandardOutput = true
        };
        process = Process.Start(info) ?? throw new Exception("Ошибка запуска " + language);
        process.StandardInput.AutoFlush = true;
    }

    public double Run(string primitive)
    {
        process.StandardInput.WriteLine(primitive);
        string line = process.StandardOutput.ReadLine();
        if (!double.TryParse(line, NumberStyles.Float, CultureInfo.InvariantCulture, out double ms)
            || !double.IsFinite(ms) || ms < 0)
            throw new InvalidOperationException("Ошибка выполнения " + primitive);
        return ms;
    }

    public void Dispose()
    {
        process.StandardInput.Close();
        process.WaitForExit();
        int code = process.ExitCode;
        process.Dispose();
        if (code != 0) throw new Exception($"Процесс завершился с кодом {code}");
    }
}

[InProcess, WarmupCount(2), IterationCount(5), InvocationCount(1)]
public class Task1Bench
{
    [ParamsAllValues] public Language Lang { get; set; }
    [ParamsAllValues] public Primitive Mode { get; set; }
    private Worker worker;
    private string name;

    [GlobalSetup]
    public void Setup()
    {
        worker = new Worker(Lang);
        name = Mode.ToString();
        worker.Run(name);
    }

    [Benchmark]
    public double Run() => worker.Run(name);

    [GlobalCleanup]
    public void Cleanup() => worker.Dispose();
}
