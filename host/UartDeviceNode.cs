using System.Buffers.Binary;
using System.Globalization;
using System.Text;
using Nuttx.DeviceTree;

namespace ST.STM32.STM32H7.Host;

public sealed record UartCapacities(uint RxRingBytes, uint RxChunkBytes, uint RxAlignment,
    uint PacketSlots, uint PacketBytes, uint SessionSlots, uint RequestSlots,
    uint Subscribers, uint CopyTxBytes, uint RxEvents);

public sealed record UartDeviceNode(string Instance, string Path, string Compatible,
    ulong DeviceId, uint ClockResourceId, uint PinResourceId, uint IrqResourceId,
    string KernelSource, uint KernelHz, PinSelection TxPin, PinSelection RxPin,
    InterruptSelection Interrupt, DmaSelection RxDma, DmaSelection TxDma,
    string RxTransport, string TxTransport, uint BaudRate, uint DataBits,
    string Parity, uint StopHalfBits, string FlowControl, string Rs485, string RxMode, string Delimiter,
    UartCapacities Capacities, string Source, string RxTransportSource, string TxTransportSource,
    bool Enabled = true, VendorHalSelection[]? Hal = null, uint RxIdleUs = 0)
    : IEarlyConsoleNode, IStm32H7DeviceNode
{
    private static readonly HashSet<string> NonDtbFields = new(StringComparer.Ordinal)
    {
        nameof(Hal), nameof(TxPin), nameof(RxPin), nameof(Interrupt), nameof(BaudRate),
        nameof(DataBits), nameof(Parity), nameof(StopHalfBits), nameof(RxTransport), nameof(TxTransport)
    };

    public string Summary => $"{Instance} {Path} — RX {RxTransport}, TX {TxTransport}";
    public EarlyConsoleSelection EarlyConsole => new(Instance, TxPin, KernelSource, KernelHz, BaudRate);
    public IReadOnlySet<string> ExcludedDtbFields => NonDtbFields;
    public IReadOnlyList<string> PlatformHeaders =>
        RxTransport == "dma" || TxTransport == "dma"
            ? ["<nuttx/typed/backend/uart.h>", "<nuttx/typed/dma.h>", "<nuttx/typed/uart.h>", "\"stm32h7xx_ll_bus.h\"", "\"stm32h7xx_ll_dma.h\""]
            : ["<nuttx/typed/backend/uart.h>", "<nuttx/typed/uart.h>", "\"stm32h7xx_ll_bus.h\""];

    public DeviceCapacityProfile CapacityProfile => new(
        Sessions: Capacities.SessionSlots,
        Requests: Capacities.RequestSlots,
        Subscriptions: Capacities.Subscribers,
        EventRingDepth: Capacities.RxEvents,
        DmaMappings: checked(
            (RxTransport == "dma" ? Capacities.RxRingBytes / Capacities.RxChunkBytes : 0u) +
            (TxTransport == "dma" ? Capacities.RequestSlots : 0u)),
        SumMacros:
        [
            ("OS_CFG_UARTS_COUNT", 1u)
        ],
        MaxMacros:
        [
            ("OS_CFG_UART_MAX_CHUNKS", Capacities.RxRingBytes / Capacities.RxChunkBytes),
            ("OS_CFG_UART_RX_POOL_BYTES", Capacities.RxRingBytes),
            ("OS_CFG_UART_MAX_PACKETS", Capacities.PacketSlots),
            ("OS_CFG_UART_PACKET_POOL_BYTES", checked(Capacities.PacketSlots * Capacities.PacketBytes)),
            ("OS_CFG_UART_MAX_TX_REQUESTS", Capacities.RequestSlots),
            ("OS_CFG_UART_TX_COPY_BYTES", Capacities.CopyTxBytes)
        ]);

    public void Validate(IPlatformHardware owner, NodeValidationContext ctx)
    {
        ctx.DevicePath(Path, Instance + ".Path");
        ctx.Check(owner.Peripherals.Contains(Instance, StringComparer.OrdinalIgnoreCase) &&
                  ctx.Instances.Add(Instance) && DeviceId > 0 &&
                  ctx.Devices.Add(DeviceId) && ctx.Paths.Add(Path), "UART identity");
        ctx.Check(new[] { Source, RxTransportSource, TxTransportSource }.All(s =>
                      !string.IsNullOrWhiteSpace(s) && !System.IO.Path.IsPathRooted(s)), "UART declaration source");
        ctx.Check(NodeValidationContext.IsTransportMode(RxTransport) &&
                  NodeValidationContext.IsTransportMode(TxTransport) && KernelHz > 0 &&
                  BaudRate > 0 && TxPin.Name != RxPin.Name && Interrupt.Number >= 0,
                  $"UART selection {Instance}");
        ctx.Check(new[] { TxPin, RxPin }.All(pin => !string.IsNullOrWhiteSpace(pin.Name) &&
                      pin.PhysicalPosition > 0), $"UART pins {Instance}");
        ctx.Check(ctx.Resources.Add(("clock", ClockResourceId)) &&
                  ctx.Resources.Add(("pin", PinResourceId)) &&
                  ctx.Resources.Add(("irq", IrqResourceId)), "UART resources");
        ctx.ClaimDma(owner, RxDma, RxTransport, RxTransportSource);
        ctx.ClaimDma(owner, TxDma, TxTransport, TxTransportSource);
        if (Enabled && ((RxTransport == "dma" && RxDma.AllowBounce) || (TxTransport == "dma" && TxDma.AllowBounce)))
            ctx.UsesBouncePool = true;
        var c = Capacities;
        ctx.Check(c.RxChunkBytes > 0 && c.RxRingBytes % c.RxChunkBytes == 0 &&
                  c.RxRingBytes / c.RxChunkBytes >= 2 && c.RxAlignment > 0 &&
                  c.RxChunkBytes % c.RxAlignment == 0 &&
                  (ulong)c.PacketSlots * c.PacketBytes <= uint.MaxValue &&
                  new[] { c.PacketSlots, c.PacketBytes, c.SessionSlots,
                          c.RequestSlots, c.Subscribers, c.CopyTxBytes, c.RxEvents }.All(v => v > 0),
                  "OSCFG_BUDGET UART capacities");
    }

    public IReadOnlyList<ConfigRequirement> GetConfigRequirements(IPlatformHardware owner)
    {
        if (!Enabled) return [];
        var list = new List<ConfigRequirement>
        {
            new("OS_UART", DefaultValue: true, Required: true, [$"{Source}: {Instance} enabled"])
        };
        bool hasDma = owner.Peripherals.Contains("dma1", StringComparer.OrdinalIgnoreCase) ||
                      owner.Peripherals.Contains("dma2", StringComparer.OrdinalIgnoreCase) ||
                      (RxDma.IsAssigned && owner.Peripherals.Contains(RxDma.Controller, StringComparer.OrdinalIgnoreCase)) ||
                      (TxDma.IsAssigned && owner.Peripherals.Contains(TxDma.Controller, StringComparer.OrdinalIgnoreCase));
        if (hasDma)
        {
            var dmaSources = new List<string>();
            if (RxTransport == "dma") dmaSources.Add($"{RxTransportSource}: {Instance}.RxTransport=Dma");
            if (TxTransport == "dma") dmaSources.Add($"{TxTransportSource}: {Instance}.TxTransport=Dma");
            list.Add(new("OS_DMA", DefaultValue: dmaSources.Count > 0, Required: dmaSources.Count > 0, dmaSources.ToArray()));
        }
        return list;
    }

    public void WriteDtbBinding(IPlatformHardware owner, Action<string, ReadOnlySpan<byte>> writeProperty)
    {
        writeProperty("family", "uart\0"u8);
        owner.WriteNodeDtbBinding(this, writeProperty);
    }

    public void AppendFingerprint(StringBuilder builder)
    {
        builder.Append("uart:").Append(Instance).Append('|').Append(Path).Append('|').Append(Compatible)
            .Append('|').Append(DeviceId)
            .Append('|').Append(ClockResourceId).Append('|').Append(PinResourceId).Append('|').Append(IrqResourceId)
            .Append('|').Append(KernelSource).Append('|').Append(KernelHz).Append('|').Append(TxPin)
            .Append('|').Append(RxPin).Append('|').Append(Interrupt).Append('|').Append(RxDma).Append('|').Append(TxDma)
            .Append('|').Append(RxTransport).Append('|').Append(TxTransport).Append('|').Append(BaudRate)
            .Append('|').Append(DataBits).Append('|').Append(Parity).Append('|').Append(StopHalfBits)
            .Append('|').Append(FlowControl).Append('|').Append(Rs485).Append('|').Append(RxMode)
            .Append('|').Append(Delimiter).Append('|').Append(Capacities).Append('|').Append(Source)
            .Append('|').Append(RxTransportSource).Append('|').Append(TxTransportSource).Append('|').Append(Enabled)
            .Append('|').Append(RxIdleUs).Append('\n');
        if (Hal != null)
            foreach (var h in Hal)
                builder.Append("hal:").Append(h.Field).Append('=').Append(h.Option).Append('\n');
    }

    private static bool IsSupportedUartCompatible(string compatible) =>
        compatible == Stm32H7PlatformDescriptionEmitter.UartCompatible ||
        (compatible.StartsWith("st,stm32h7", StringComparison.Ordinal) &&
         compatible.EndsWith("-uart", StringComparison.Ordinal));

    public void ValidateStm32H7(PlatformHardware hardware, Stm32H7GraphValidationContext ctx)
    {
        _ = hardware;
        if (!IsSupportedUartCompatible(Compatible))
            throw new InvalidDataException($"No STM32H7 UART driver matches {Instance} ({Compatible}).");
        if (Capacities.RxAlignment == 0 || Capacities.RxChunkBytes == 0 ||
            Capacities.RxChunkBytes % Capacities.RxAlignment != 0 ||
            Capacities.RxRingBytes == 0 || Capacities.RxRingBytes % Capacities.RxChunkBytes != 0)
            throw new InvalidDataException("STM32H7 UART RX chunks must own complete aligned cache lines: " + Path);

        ctx.AddUartInstance(Stm32H7SerialProjection.ParseInstanceNumber(Instance));
        ctx.AddDevice(DeviceId, Path);
        ctx.ClaimPin(TxPin.Name, Instance + ".Tx");
        ctx.ClaimPin(RxPin.Name, Instance + ".Rx");
        ctx.AddIrq(Interrupt.Number);
        ctx.AddResource("clock", ClockResourceId);
        ctx.AddResource("pin", PinResourceId);
        ctx.AddResource("irq", IrqResourceId);
        if (RxTransport == "dma")
            ClaimStm32H7Dma(ctx, RxDma, ".Dma.Rx");
        if (TxTransport == "dma")
            ClaimStm32H7Dma(ctx, TxDma, ".Dma.Tx");
    }

    private void ClaimStm32H7Dma(Stm32H7GraphValidationContext ctx, DmaSelection dma, string suffix)
    {
        if (!dma.IsAssigned)
            throw new InvalidDataException($"Missing STM32H7 DMA route for {Instance}{suffix}.");
        ctx.AddResource("dma", dma.ResourceId);
        ctx.ClaimDmaStream(dma.Controller, dma.Stream, Instance + suffix);
        ctx.AddIrq(dma.Interrupt.Number);
        ctx.AddDmaChannel(dma.ChannelId);
        ctx.AddDmaRoute(dma.RouteId);
    }

    public void WriteStm32H7DtbBinding(PlatformHardware hardware, Action<string, ReadOnlySpan<byte>> writeProperty)
    {
        var uartCells = Stm32H7SerialProjection.Project(hardware, this).Cells;
        var bytes = new byte[uartCells.Length * sizeof(uint)];
        for (int i = 0; i < uartCells.Length; ++i)
            BinaryPrimitives.WriteUInt32BigEndian(bytes.AsSpan(i * sizeof(uint)), uartCells[i]);
        writeProperty(Stm32H7PlatformExporter.SerialBindingName, bytes);
    }

    public string EmitPlatformDevice(PlatformHardware hardware, int index,
        IReadOnlyDictionary<string, string> vhal, StringBuilder c)
    {
        static string U(uint value) => value.ToString(CultureInfo.InvariantCulture) + "u";
        static string U64(ulong value) => "UINT64_C(" + value.ToString(CultureInfo.InvariantCulture) + ")";
        static string Token(string value) => value.Replace('-', '_').ToUpperInvariant();
        static string HalPinEntry(PinSelection p, string uartInstance)
        {
            string port = Stm32H7SerialProjection.HalGpioPort(p);
            string pinMask = Stm32H7SerialProjection.HalGpioPinMask(p);
            return $$"""
                {
                  .port = {{port}},
                  .ahb4_periph = {{Stm32H7SerialProjection.LlGpioAhb4Periph(p)}},
                  .port_index = {{U(Stm32H7SerialProjection.GpioPortIndex(p))}},
                  .has_sleep = 1u,
                  .active =
                  {
                    .Pin = {{pinMask}},
                    .Mode = {{Stm32H7SerialProjection.HalPinMode(p)}},
                    .Pull = {{Stm32H7SerialProjection.HalPinPull(p)}},
                    .Speed = {{Stm32H7SerialProjection.HalPinSpeed(p)}},
                    .Alternate = {{Stm32H7SerialProjection.HalPinAlternate(p, uartInstance)}}
                  },
                  .sleep =
                  {
                    .Pin = {{pinMask}},
                    .Mode = GPIO_MODE_ANALOG,
                    .Pull = GPIO_NOPULL,
                    .Speed = GPIO_SPEED_FREQ_LOW
                  }
                }
            """;
        }
        static string HalDmaLink(string hwVar, string linkVar, DmaSelection dma,
            IReadOnlyDictionary<string, string> hal, string dir, bool isRx)
        {
            string fifoMode = isRx
                ? "DMA_FIFOMODE_DISABLE"
                : hal.GetValueOrDefault($"dma.{dir}.Init.FIFOMode", "DMA_FIFOMODE_DISABLE");
            return $$"""
            static const stm32h7_dma_route_hw_config {{hwVar}} =
            {
              .controller = {{dma.Controller}},
              .stream = {{hal[$"dma.{dir}.Instance"]}},
              .ll_stream = {{Stm32H7SerialProjection.LlDmaStream(dma)}},
              .ahb1_periph = {{Stm32H7SerialProjection.LlDmaAhb1Periph(dma)}},
              .irqn = {{hal[$"nvic.{dir}.IRQn"]}},
              .irq_priority = {{U(dma.Interrupt.Priority)}},
              .init =
              {
                .Request = {{hal[$"dma.{dir}.Init.Request"]}},
                .Direction = {{hal[$"dma.{dir}.Init.Direction"]}},
                .PeriphInc = {{hal[$"dma.{dir}.Init.PeriphInc"]}},
                .MemInc = {{hal[$"dma.{dir}.Init.MemInc"]}},
                .PeriphDataAlignment = {{hal[$"dma.{dir}.Init.PeriphDataAlignment"]}},
                .MemDataAlignment = {{hal[$"dma.{dir}.Init.MemDataAlignment"]}},
                .Mode = {{hal[$"dma.{dir}.Init.Mode"]}},
                .Priority = {{hal[$"dma.{dir}.Init.Priority"]}},
                .FIFOMode = {{fifoMode}},
                .FIFOThreshold = {{hal[$"dma.{dir}.Init.FIFOThreshold"]}},
                .MemBurst = {{hal[$"dma.{dir}.Init.MemBurst"]}},
                .PeriphBurst = {{hal[$"dma.{dir}.Init.PeriphBurst"]}}
              }
            };
            static const os_dma_link_desc {{linkVar}} =
            {
              .provider_device_id = STM32H7_PROVIDER_DEV_DMA,
              .master_id = {{U(dma.MasterId)}},
              .allow_bounce = {{(dma.AllowBounce ? "1u" : "0u")}},
              .address_align = 1u,
              .length_granule = 1u,
              .max_transfer_bytes = 65535u,
              .channel_id = {{U(dma.ChannelId)}},
              .hw_config = &{{hwVar}}
            };
            """;
        }

        _ = vhal;
        var caps = Capacities;
        var hal = Stm32H7SerialProjection.Options(hardware, this);
        string tag = $"uart{index}";
        string periphClk = Stm32H7SerialProjection.HalUartPeriphClk(Instance);

        c.AppendLine($"static const stm32h7_clock_hw_config k_{tag}_clk_hw =");
        c.AppendLine("{");
        c.AppendLine($"  .bus_group = {Stm32H7SerialProjection.LlUartBusGroup(Instance)},");
        c.AppendLine($"  .ll_bus_periph = {Stm32H7SerialProjection.LlUartBusPeriph(Instance)},");
        c.AppendLine($"  .hal_periph_clk = {periphClk}");
        c.AppendLine("};");

        c.AppendLine($"static const stm32h7_pin_hw_entry k_{tag}_pin_items[] =");
        c.AppendLine("{");
        c.AppendLine($"{HalPinEntry(TxPin, Instance)},");
        c.AppendLine(HalPinEntry(RxPin, Instance));
        c.AppendLine("};");
        c.AppendLine($"static const stm32h7_pin_state_hw_config k_{tag}_pin_hw =");
        c.AppendLine("{");
        c.AppendLine($"  .entries = k_{tag}_pin_items, .entry_count = 2u");
        c.AppendLine("};");

        c.AppendLine($"static const stm32h7_irq_hw_config k_{tag}_irq_hw =");
        c.AppendLine("{");
        c.AppendLine($"  .irqn = {hal["nvic.uart.IRQn"]}, .priority = {U(Interrupt.Priority)}");
        c.AppendLine("};");

        c.AppendLine($"static const os_device_resource k_{tag}_res[] =");
        c.AppendLine("{");
        c.AppendLine($"  {{ .kind = OS_RESOURCE_CLOCK, .provider_device_id = STM32H7_PROVIDER_DEV_RCC,  .config = &k_{tag}_clk_hw }},");
        c.AppendLine($"  {{ .kind = OS_RESOURCE_PIN,   .provider_device_id = STM32H7_PROVIDER_DEV_GPIO, .config = &k_{tag}_pin_hw }},");
        c.AppendLine($"  {{ .kind = OS_RESOURCE_IRQ,   .provider_device_id = STM32H7_PROVIDER_DEV_IRQ,  .config = &k_{tag}_irq_hw }}");
        c.AppendLine("};");

        string rxDmaPtr = "NULL";
        if (RxTransport == "dma")
        {
            c.AppendLine(HalDmaLink($"k_{tag}_rx_dma_hw", $"k_{tag}_rx_dma", RxDma, hal, "rx", isRx: true));
            rxDmaPtr = $"&k_{tag}_rx_dma";
        }

        string txDmaPtr = "NULL";
        if (TxTransport == "dma")
        {
            c.AppendLine(HalDmaLink($"k_{tag}_tx_dma_hw", $"k_{tag}_tx_dma", TxDma, hal, "tx", isRx: false));
            txDmaPtr = $"&k_{tag}_tx_dma";
        }

        c.AppendLine($"static const stm32h7_uart_hw_config k_{tag}_hw =");
        c.AppendLine("{");
        c.AppendLine($"  .instance = {hal["uart.Instance"]},");
        c.AppendLine("  .enable_fifo = 1u,");
        c.AppendLine("  .tx_fifo_thresh = UART_TXFIFO_THRESHOLD_1_8,");
        c.AppendLine("  .rx_fifo_thresh = UART_RXFIFO_THRESHOLD_1_8,");
        c.AppendLine($"  .hal_periph_clk = {periphClk},");
        c.AppendLine("  .init_defaults =");
        c.AppendLine("  {");
        c.AppendLine($"    .BaudRate = {U(BaudRate)},");
        c.AppendLine($"    .WordLength = {Stm32H7SerialProjection.HalUartWordLength(DataBits, Parity)},");
        c.AppendLine($"    .StopBits = {Stm32H7SerialProjection.HalUartStopBits(StopHalfBits)},");
        c.AppendLine($"    .Parity = {Stm32H7SerialProjection.HalUartParity(Parity)},");
        c.AppendLine("    .Mode = UART_MODE_TX_RX,");
        c.AppendLine($"    .HwFlowCtl = {Stm32H7SerialProjection.HalUartFlowControl(FlowControl)},");
        c.AppendLine($"    .OverSampling = {hal["uart.Init.OverSampling"]},");
        c.AppendLine($"    .OneBitSampling = {hal["uart.Init.OneBitSampling"]},");
        c.AppendLine($"    .ClockPrescaler = {hal["uart.Init.ClockPrescaler"]}");
        c.AppendLine("  },");
        c.AppendLine("  .adv_defaults = { .AdvFeatureInit = UART_ADVFEATURE_NO_INIT }");
        c.AppendLine("};");

        bool rawChunk = RxMode == "raw-chunk";
        string profPktBytes = rawChunk ? "0u" : U(caps.PacketBytes);
        string profPktCount = rawChunk ? "0u" : U(caps.PacketSlots);

        c.AppendLine($"static const os_uart_port_config k_{tag}_cfg =");
        c.AppendLine("{");
        c.AppendLine("  .defaults =");
        c.AppendLine("  {");
        c.AppendLine("    .open =");
        c.AppendLine("    {");
        c.AppendLine($"      .rx_ring_bytes = {U(caps.RxRingBytes)}, .rx_chunk_bytes = {U(caps.RxChunkBytes)},");
        c.AppendLine($"      .rx_profile = {{ .mode = OS_UART_RX_{Token(RxMode)}, .delimiter = OS_UART_DELIMITER_{Token(Delimiter)}, .max_packet_bytes = {profPktBytes}, .packet_pool_count = {profPktCount} }}");
        c.AppendLine("    },");
        c.AppendLine("    .initial_line =");
        c.AppendLine("    {");
        c.AppendLine($"      .baudrate = {U(BaudRate)}, .data_bits = {U(DataBits)}, .parity = OS_UART_PARITY_{Token(Parity)},");
        c.AppendLine($"      .stop_half_bits = {U(StopHalfBits)}, .flow_control = OS_UART_FLOW_{Token(FlowControl)},");
        c.AppendLine($"      .rs485_mode = OS_UART_RS485_{Token(Rs485)}, .rx_idle_us = {U(RxIdleUs)}");
        c.AppendLine("    }");
        c.AppendLine("  },");
        c.AppendLine("  .capacity =");
        c.AppendLine("  {");
        c.AppendLine($"    .rx_ring_bytes = {U(caps.RxRingBytes)},");
        c.AppendLine($"    .rx_chunk_slots = {U(caps.RxRingBytes / caps.RxChunkBytes)},");
        c.AppendLine($"    .rx_chunk_bytes = {U(caps.RxChunkBytes)},");
        c.AppendLine($"    .packet_pool_count = {U(caps.PacketSlots)},");
        c.AppendLine($"    .max_packet_bytes = {U(caps.PacketBytes)},");
        c.AppendLine($"    .tx_request_quota = {U(caps.RequestSlots)},");
        c.AppendLine($"    .tx_copy_bytes = {U(caps.CopyTxBytes)}");
        c.AppendLine("  },");
        c.AppendLine($"  .rx_mode = OS_TRANSPORT_MODE_{Token(RxTransport)},");
        c.AppendLine($"  .tx_mode = OS_TRANSPORT_MODE_{Token(TxTransport)},");
        c.AppendLine($"  .rx_dma = {rxDmaPtr},");
        c.AppendLine($"  .tx_dma = {txDmaPtr}");
        c.AppendLine("};");
        c.AppendLine();

        return $$"""
          {
            .device_id = {{U64(DeviceId)}},
            .parent_device_id = 0u,
            .family_id = OS_FAMILY_UART,
            .init_level = OS_INIT_LEVEL_BUS,
            .path = {{Stm32H7PlatformDescriptionEmitter.QuoteC(Path)}},
            .compatible = {{Stm32H7PlatformDescriptionEmitter.QuoteC(Stm32H7PlatformDescriptionEmitter.UartCompatible)}},
            .resources = k_{{tag}}_res,
            .resource_count = 3u,
            .hw_config = &k_{{tag}}_hw,
            .family_config = &k_{{tag}}_cfg
          }
        """;
    }
}
