// Generated from host/h723.host-shape.def. Do not edit.
namespace ST.STM32.STM32H7.STM32H723;
public static class H723Common
{
    public static ST.STM32.STM32H7.Peripheral FDCAN1 { get; } = new("FDCAN1");
    public static ST.STM32.STM32H7.Peripheral FDCAN2 { get; } = new("FDCAN2");
    public static ST.STM32.STM32H7.Peripheral FDCAN3 { get; } = new("FDCAN3");
    public static ST.STM32.STM32H7.Peripheral SPI1 { get; } = new("SPI1");
    public static ST.STM32.STM32H7.Peripheral SPI2 { get; } = new("SPI2");
    public static ST.STM32.STM32H7.Peripheral SPI3 { get; } = new("SPI3");
    public static ST.STM32.STM32H7.Peripheral SPI4 { get; } = new("SPI4");
    public static ST.STM32.STM32H7.Peripheral SPI6 { get; } = new("SPI6");
    public static ST.STM32.STM32H7.Peripheral UART4 { get; } = new("UART4");
    public static ST.STM32.STM32H7.Peripheral UART5 { get; } = new("UART5");
    public static ST.STM32.STM32H7.Peripheral UART7 { get; } = new("UART7");
    public static ST.STM32.STM32H7.Peripheral UART8 { get; } = new("UART8");
    public static ST.STM32.STM32H7.Peripheral UART9 { get; } = new("UART9");
    public static ST.STM32.STM32H7.Peripheral USART1 { get; } = new("USART1");
    public static ST.STM32.STM32H7.Peripheral USART10 { get; } = new("USART10");
    public static ST.STM32.STM32H7.Peripheral USART2 { get; } = new("USART2");
    public static ST.STM32.STM32H7.Peripheral USART3 { get; } = new("USART3");
    public static ST.STM32.STM32H7.Peripheral USART6 { get; } = new("USART6");
}
public static class STM32H723VGT6
{
    public static ST.STM32.STM32H7.PartSelection Chip { get; } = new("STM32H723VGT6", "LQFP100", "STM32H723VGTx.xml", "601987014A6E79245C9C6CA8F34B280935E20D1FE25BFBE18A9AD1A1FCD51116",
    [
        new("PE2", 1, ["DEBUG_TRACECLK", "ETH_TXD3", "FMC_A23", "OCTOSPIM_P1_IO2", "SAI1_CK1", "SAI1_MCLK_A", "SAI4_CK1", "SAI4_MCLK_A", "SPI4_SCK", "USART10_RX", "GPIO"]),
        new("PE3", 2, ["DEBUG_TRACED0", "FMC_A19", "SAI1_SD_B", "SAI4_SD_B", "TIM15_BKIN", "USART10_TX", "GPIO"]),
        new("PE4", 3, ["DCMI_D4", "DEBUG_TRACED1", "DFSDM1_DATIN3", "FMC_A20", "LTDC_B0", "PSSI_D4", "SAI1_D2", "SAI1_FS_A", "SAI4_D2", "SAI4_FS_A", "SPI4_NSS", "TIM15_CH1N", "GPIO"]),
        new("PE5", 4, ["DCMI_D6", "DEBUG_TRACED2", "DFSDM1_CKIN3", "FMC_A21", "LTDC_G0", "PSSI_D6", "SAI1_CK2", "SAI1_SCK_A", "SAI4_CK2", "SAI4_SCK_A", "SPI4_MISO", "TIM15_CH1", "GPIO"]),
        new("PE6", 5, ["DCMI_D7", "DEBUG_TRACED3", "FMC_A22", "LTDC_G1", "PSSI_D7", "SAI1_D1", "SAI1_SD_A", "SAI4_D1", "SAI4_MCLK_B", "SAI4_SD_A", "SPI4_MOSI", "TIM15_CH2", "TIM1_BKIN2", "TIM1_BKIN2_COMP1", "TIM1_BKIN2_COMP2", "GPIO"]),
        new("PC13", 7, ["PWR_WKUP4", "RTC_OUT_ALARM", "RTC_OUT_CALIB", "RTC_TAMP1", "RTC_TS", "GPIO"]),
        new("PC14-OSC32_IN", 8, ["RCC_OSC32_IN", "GPIO"]),
        new("PC15-OSC32_OUT", 9, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "RCC_OSC32_OUT", "GPIO"]),
        new("PH0-OSC_IN", 12, ["RCC_OSC_IN", "GPIO"]),
        new("PH1-OSC_OUT", 13, ["RCC_OSC_OUT", "GPIO"]),
        new("PC0", 15, ["ADC1_INP10", "ADC2_INP10", "ADC3_INP10", "DFSDM1_CKIN0", "DFSDM1_DATIN4", "FMC_A25", "FMC_D12", "FMC_DA12", "FMC_SDNWE", "LTDC_G2", "LTDC_R5", "SAI4_FS_B", "USB_OTG_HS_ULPI_STP", "GPIO"]),
        new("PC1", 16, ["ADC1_INN10", "ADC1_INP11", "ADC2_INN10", "ADC2_INP11", "ADC3_INN10", "ADC3_INP11", "DEBUG_TRACED0", "DFSDM1_CKIN4", "DFSDM1_DATIN0", "ETH_MDC", "I2S2_SDO", "LTDC_G5", "MDIOS_MDC", "OCTOSPIM_P1_IO4", "PWR_WKUP6", "RTC_TAMP3", "SAI1_D1", "SAI1_SD_A", "SAI4_D1", "SAI4_SD_A", "SDMMC2_CK", "SPI2_MOSI", "GPIO"]),
        new("PC2_C", 17, ["ADC3_INN1", "ADC3_INP0", "DFSDM1_CKIN1", "DFSDM1_CKOUT", "ETH_TXD2", "FMC_SDNE0", "I2S2_SDI", "OCTOSPIM_P1_IO2", "OCTOSPIM_P1_IO5", "PWR_CSTOP", "SPI2_MISO", "USB_OTG_HS_ULPI_DIR", "GPIO"]),
        new("PC3_C", 18, ["ADC3_INP1", "DFSDM1_DATIN1", "ETH_TX_CLK", "FMC_SDCKE0", "I2S2_SDO", "OCTOSPIM_P1_IO0", "OCTOSPIM_P1_IO6", "PWR_CSLEEP", "SPI2_MOSI", "USB_OTG_HS_ULPI_NXT", "GPIO"]),
        new("PA0", 22, ["ADC1_INP16", "ETH_CRS", "FMC_A19", "I2S6_WS", "PWR_WKUP1", "SAI4_SD_B", "SDMMC2_CMD", "SPI6_NSS", "TIM15_BKIN", "TIM2_CH1", "TIM2_ETR", "TIM5_CH1", "TIM8_ETR", "UART4_TX", "USART2_CTS", "USART2_NSS", "GPIO"]),
        new("PA1", 23, ["ADC1_INN16", "ADC1_INP17", "ETH_REF_CLK", "ETH_RX_CLK", "LPTIM3_OUT", "LTDC_R2", "OCTOSPIM_P1_DQS", "OCTOSPIM_P1_IO3", "SAI4_MCLK_B", "TIM15_CH1N", "TIM2_CH2", "TIM5_CH2", "UART4_RX", "USART2_DE", "USART2_RTS", "GPIO"]),
        new("PA2", 24, ["ADC1_INP14", "ADC2_INP14", "ETH_MDIO", "LPTIM4_OUT", "LTDC_R1", "MDIOS_MDIO", "OCTOSPIM_P1_IO0", "PWR_WKUP2", "SAI4_SCK_B", "TIM15_CH1", "TIM2_CH3", "TIM5_CH3", "USART2_TX", "GPIO"]),
        new("PA3", 25, ["ADC1_INP15", "ADC2_INP15", "ETH_COL", "I2S6_MCK", "LPTIM5_OUT", "LTDC_B2", "LTDC_B5", "OCTOSPIM_P1_CLK", "OCTOSPIM_P1_IO2", "TIM15_CH2", "TIM2_CH4", "TIM5_CH4", "USART2_RX", "USB_OTG_HS_ULPI_D0", "GPIO"]),
        new("PA4", 28, ["ADC1_INP18", "ADC2_INP18", "DAC1_OUT1", "DCMI_HSYNC", "FMC_D8", "FMC_DA8", "I2S1_WS", "I2S3_WS", "I2S6_WS", "LTDC_VSYNC", "PSSI_DE", "SPI1_NSS", "SPI3_NSS", "SPI6_NSS", "TIM5_ETR", "USART2_CK", "GPIO"]),
        new("PA5", 29, ["ADC1_INN18", "ADC1_INP19", "ADC2_INN18", "ADC2_INP19", "DAC1_OUT2", "FMC_D9", "FMC_DA9", "I2S1_CK", "I2S6_CK", "LTDC_R4", "PSSI_D14", "PWR_NDSTOP2", "SPI1_SCK", "SPI6_SCK", "TIM2_CH1", "TIM2_ETR", "TIM8_CH1N", "USB_OTG_HS_ULPI_CK", "GPIO"]),
        new("PA6", 30, ["ADC1_INP3", "ADC2_INP3", "DCMI_PIXCLK", "I2S1_SDI", "I2S6_SDI", "LTDC_G2", "MDIOS_MDC", "OCTOSPIM_P1_IO3", "PSSI_PDCK", "SPI1_MISO", "SPI6_MISO", "TIM13_CH1", "TIM1_BKIN", "TIM1_BKIN_COMP1", "TIM1_BKIN_COMP2", "TIM3_CH1", "TIM8_BKIN", "TIM8_BKIN_COMP1", "TIM8_BKIN_COMP2", "GPIO"]),
        new("PA7", 31, ["ADC1_INN3", "ADC1_INP7", "ADC2_INN3", "ADC2_INP7", "ETH_CRS_DV", "ETH_RX_DV", "FMC_SDNWE", "I2S1_SDO", "I2S6_SDO", "LTDC_VSYNC", "OCTOSPIM_P1_IO2", "OPAMP1_VINM", "SPI1_MOSI", "SPI6_MOSI", "TIM14_CH1", "TIM1_CH1N", "TIM3_CH2", "TIM8_CH1N", "GPIO"]),
        new("PC4", 32, ["ADC1_INP4", "ADC2_INP4", "COMP1_INM", "DFSDM1_CKIN2", "ETH_RXD0", "FMC_A22", "FMC_SDNE0", "I2S1_MCK", "LTDC_R7", "OPAMP1_VOUT", "SDMMC2_CKIN", "SPDIFRX1_IN2", "GPIO"]),
        new("PC5", 33, ["ADC1_INN4", "ADC1_INP8", "ADC2_INN4", "ADC2_INP8", "COMP1_OUT", "DFSDM1_DATIN2", "ETH_RXD1", "FMC_SDCKE0", "LTDC_DE", "OCTOSPIM_P1_DQS", "OPAMP1_VINM", "PSSI_D15", "SAI1_D3", "SAI4_D3", "SPDIFRX1_IN3", "GPIO"]),
        new("PB0", 34, ["ADC1_INN5", "ADC1_INP9", "ADC2_INN5", "ADC2_INP9", "COMP1_INP", "DFSDM1_CKOUT", "ETH_RXD2", "LTDC_G1", "LTDC_R3", "OCTOSPIM_P1_IO1", "OPAMP1_VINP", "TIM1_CH2N", "TIM3_CH3", "TIM8_CH2N", "UART4_CTS", "USB_OTG_HS_ULPI_D1", "GPIO"]),
        new("PB1", 35, ["ADC1_INP5", "ADC2_INP5", "COMP1_INM", "DFSDM1_DATIN1", "ETH_RXD3", "LTDC_G0", "LTDC_R6", "OCTOSPIM_P1_IO0", "TIM1_CH3N", "TIM3_CH4", "TIM8_CH3N", "USB_OTG_HS_ULPI_D2", "GPIO"]),
        new("PB2", 36, ["COMP1_INP", "DFSDM1_CKIN1", "ETH_TX_ER", "I2S3_SDO", "OCTOSPIM_P1_CLK", "OCTOSPIM_P1_DQS", "RTC_OUT_ALARM", "RTC_OUT_CALIB", "SAI1_D1", "SAI1_SD_A", "SAI4_D1", "SAI4_SD_A", "SPI3_MOSI", "TIM23_ETR", "GPIO"]),
        new("PE7", 37, ["COMP2_INM", "DFSDM1_DATIN2", "FMC_D4", "FMC_DA4", "OCTOSPIM_P1_IO4", "OPAMP2_VOUT", "TIM1_ETR", "UART7_RX", "GPIO"]),
        new("PE8", 38, ["COMP2_OUT", "DFSDM1_CKIN2", "FMC_D5", "FMC_DA5", "OCTOSPIM_P1_IO5", "OPAMP2_VINM", "TIM1_CH1N", "UART7_TX", "GPIO"]),
        new("PE9", 39, ["COMP2_INP", "DAC1_EXTI9", "DFSDM1_CKOUT", "FMC_D6", "FMC_DA6", "OCTOSPIM_P1_IO6", "OPAMP2_VINP", "TIM1_CH1", "UART7_DE", "UART7_RTS", "GPIO"]),
        new("PE10", 40, ["COMP2_INM", "DFSDM1_DATIN4", "FMC_D7", "FMC_DA7", "OCTOSPIM_P1_IO7", "TIM1_CH2N", "UART7_CTS", "GPIO"]),
        new("PE11", 41, ["ADC1_EXTI11", "ADC2_EXTI11", "ADC3_EXTI11", "COMP2_INP", "DFSDM1_CKIN4", "FMC_D8", "FMC_DA8", "LTDC_G3", "OCTOSPIM_P1_NCS", "SAI4_SD_B", "SPI4_NSS", "TIM1_CH2", "GPIO"]),
        new("PE12", 42, ["COMP1_OUT", "DFSDM1_DATIN5", "FMC_D9", "FMC_DA9", "LTDC_B4", "SAI4_SCK_B", "SPI4_SCK", "TIM1_CH3N", "GPIO"]),
        new("PE13", 43, ["COMP2_OUT", "DFSDM1_CKIN5", "FMC_D10", "FMC_DA10", "LTDC_DE", "SAI4_FS_B", "SPI4_MISO", "TIM1_CH3", "GPIO"]),
        new("PE14", 44, ["FMC_D11", "FMC_DA11", "LTDC_CLK", "SAI4_MCLK_B", "SPI4_MOSI", "TIM1_CH4", "GPIO"]),
        new("PE15", 45, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "FMC_D12", "FMC_DA12", "LTDC_R7", "TIM1_BKIN", "TIM1_BKIN_COMP1", "TIM1_BKIN_COMP2", "USART10_CK", "GPIO"]),
        new("PB10", 46, ["DFSDM1_DATIN7", "ETH_RX_ER", "I2C2_SCL", "I2S2_CK", "LPTIM2_IN1", "LTDC_G4", "OCTOSPIM_P1_NCS", "SPI2_SCK", "TIM2_CH3", "USART3_TX", "USB_OTG_HS_ULPI_D3", "GPIO"]),
        new("PB11", 47, ["ADC1_EXTI11", "ADC2_EXTI11", "ADC3_EXTI11", "DFSDM1_CKIN7", "ETH_TX_EN", "I2C2_SDA", "LPTIM2_ETR", "LTDC_G5", "TIM2_CH4", "USART3_RX", "USB_OTG_HS_ULPI_D4", "GPIO"]),
        new("PB12", 51, ["DFSDM1_DATIN1", "ETH_TXD0", "FDCAN2_RX", "I2C2_SMBA", "I2S2_WS", "OCTOSPIM_P1_IO0", "OCTOSPIM_P1_NCLK", "SPI2_NSS", "TIM1_BKIN", "TIM1_BKIN_COMP1", "TIM1_BKIN_COMP2", "UART5_RX", "USART3_CK", "USB_OTG_HS_ULPI_D5", "GPIO"]),
        new("PB13", 52, ["DCMI_D2", "DFSDM1_CKIN1", "ETH_TXD1", "FDCAN2_TX", "I2S2_CK", "LPTIM2_OUT", "OCTOSPIM_P1_IO2", "PSSI_D2", "SDMMC1_D0", "SPI2_SCK", "TIM1_CH1N", "UART5_TX", "USART3_CTS", "USART3_NSS", "USB_OTG_HS_ULPI_D6", "GPIO"]),
        new("PB14", 53, ["DFSDM1_DATIN2", "FMC_D10", "FMC_DA10", "I2S2_SDI", "LTDC_CLK", "SDMMC2_D0", "SPI2_MISO", "TIM12_CH1", "TIM1_CH2N", "TIM8_CH2N", "UART4_DE", "UART4_RTS", "USART1_TX", "USART3_DE", "USART3_RTS", "GPIO"]),
        new("PB15", 54, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "DFSDM1_CKIN2", "FMC_D11", "FMC_DA11", "I2S2_SDO", "LTDC_G7", "RTC_REFIN", "SDMMC2_D1", "SPI2_MOSI", "TIM12_CH2", "TIM1_CH3N", "TIM8_CH3N", "UART4_CTS", "USART1_RX", "GPIO"]),
        new("PD8", 55, ["DFSDM1_CKIN3", "FMC_D13", "FMC_DA13", "SPDIFRX1_IN1", "USART3_TX", "GPIO"]),
        new("PD9", 56, ["DAC1_EXTI9", "DFSDM1_DATIN3", "FMC_D14", "FMC_DA14", "USART3_RX", "GPIO"]),
        new("PD10", 57, ["DFSDM1_CKOUT", "FMC_D15", "FMC_DA15", "LTDC_B3", "USART3_CK", "GPIO"]),
        new("PD11", 58, ["ADC1_EXTI11", "ADC2_EXTI11", "ADC3_EXTI11", "FMC_A16", "FMC_CLE", "I2C4_SMBA", "LPTIM2_IN2", "OCTOSPIM_P1_IO0", "SAI4_SD_A", "USART3_CTS", "USART3_NSS", "GPIO"]),
        new("PD12", 59, ["DCMI_D12", "FDCAN3_RX", "FMC_A17", "FMC_ALE", "I2C4_SCL", "LPTIM1_IN1", "LPTIM2_IN1", "OCTOSPIM_P1_IO1", "PSSI_D12", "SAI4_FS_A", "TIM4_CH1", "USART3_DE", "USART3_RTS", "GPIO"]),
        new("PD13", 60, ["DCMI_D13", "FDCAN3_TX", "FMC_A18", "I2C4_SDA", "LPTIM1_OUT", "OCTOSPIM_P1_IO3", "PSSI_D13", "SAI4_SCK_A", "TIM4_CH2", "UART9_DE", "UART9_RTS", "GPIO"]),
        new("PD14", 61, ["FMC_D0", "FMC_DA0", "TIM4_CH3", "UART8_CTS", "UART9_RX", "GPIO"]),
        new("PD15", 62, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "FMC_D1", "FMC_DA1", "TIM4_CH4", "UART8_DE", "UART8_RTS", "UART9_TX", "GPIO"]),
        new("PC6", 63, ["DCMI_D0", "DFSDM1_CKIN3", "FMC_NWAIT", "I2S2_MCK", "LTDC_HSYNC", "PSSI_D0", "SDMMC1_D0DIR", "SDMMC1_D6", "SDMMC2_D6", "SWPMI1_IO", "TIM3_CH1", "TIM8_CH1", "USART6_TX", "GPIO"]),
        new("PC7", 64, ["DCMI_D1", "DEBUG_TRGIO", "DFSDM1_DATIN3", "FMC_NE1", "I2S3_MCK", "LTDC_G6", "PSSI_D1", "SDMMC1_D123DIR", "SDMMC1_D7", "SDMMC2_D7", "SWPMI1_TX", "TIM3_CH2", "TIM8_CH2", "USART6_RX", "GPIO"]),
        new("PC8", 65, ["DCMI_D2", "DEBUG_TRACED1", "FMC_INT", "FMC_NCE", "FMC_NE2", "PSSI_D2", "SDMMC1_D0", "SWPMI1_RX", "TIM3_CH3", "TIM8_CH3", "UART5_DE", "UART5_RTS", "USART6_CK", "GPIO"]),
        new("PC9", 66, ["DAC1_EXTI9", "DCMI_D3", "I2C3_SDA", "I2C5_SDA", "I2S_CKIN", "LTDC_B2", "LTDC_G3", "OCTOSPIM_P1_IO0", "PSSI_D3", "RCC_MCO_2", "SDMMC1_D1", "SWPMI1_SUSPEND", "TIM3_CH4", "TIM8_CH4", "UART5_CTS", "GPIO"]),
        new("PA8", 67, ["I2C3_SCL", "I2C5_SCL", "LTDC_B3", "LTDC_R6", "RCC_MCO_1", "TIM1_CH1", "TIM8_BKIN2", "TIM8_BKIN2_COMP1", "TIM8_BKIN2_COMP2", "UART7_RX", "USART1_CK", "USB_OTG_HS_SOF", "GPIO"]),
        new("PA9", 68, ["DAC1_EXTI9", "DCMI_D0", "ETH_TX_ER", "I2C3_SMBA", "I2C5_SMBA", "I2S2_CK", "LPUART1_TX", "LTDC_R5", "PSSI_D0", "SPI2_SCK", "TIM1_CH2", "USART1_TX", "USB_OTG_HS_VBUS", "GPIO"]),
        new("PA10", 69, ["DCMI_D1", "LPUART1_RX", "LTDC_B1", "LTDC_B4", "MDIOS_MDIO", "PSSI_D1", "TIM1_CH3", "USART1_RX", "USB_OTG_HS_ID", "GPIO"]),
        new("PA11", 70, ["ADC1_EXTI11", "ADC2_EXTI11", "ADC3_EXTI11", "FDCAN1_RX", "I2S2_WS", "LPUART1_CTS", "LTDC_R4", "SPI2_NSS", "TIM1_CH4", "UART4_RX", "USART1_CTS", "USART1_NSS", "USB_OTG_HS_DM", "GPIO"]),
        new("PA12", 71, ["FDCAN1_TX", "I2S2_CK", "LPUART1_DE", "LPUART1_RTS", "LTDC_R5", "SAI4_FS_B", "SPI2_SCK", "TIM1_BKIN2", "TIM1_ETR", "UART4_TX", "USART1_DE", "USART1_RTS", "USB_OTG_HS_DP", "GPIO"]),
        new("PA13(JTMS/SWDIO)", 72, ["DEBUG_JTMS-SWDIO", "GPIO"]),
        new("PA14(JTCK/SWCLK)", 76, ["DEBUG_JTCK-SWCLK", "GPIO"]),
        new("PA15(JTDI)", 77, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "CEC", "DEBUG_JTDI", "I2S1_WS", "I2S3_WS", "I2S6_WS", "LTDC_B6", "LTDC_R3", "SPI1_NSS", "SPI3_NSS", "SPI6_NSS", "TIM2_CH1", "TIM2_ETR", "UART4_DE", "UART4_RTS", "UART7_TX", "GPIO"]),
        new("PC10", 78, ["DCMI_D8", "DFSDM1_CKIN5", "I2C5_SDA", "I2S3_CK", "LTDC_B1", "LTDC_R2", "OCTOSPIM_P1_IO1", "PSSI_D8", "SDMMC1_D2", "SPI3_SCK", "SWPMI1_RX", "UART4_TX", "USART3_TX", "GPIO"]),
        new("PC11", 79, ["ADC1_EXTI11", "ADC2_EXTI11", "ADC3_EXTI11", "DCMI_D4", "DFSDM1_DATIN5", "I2C5_SCL", "I2S3_SDI", "LTDC_B4", "OCTOSPIM_P1_NCS", "PSSI_D4", "SDMMC1_D3", "SPI3_MISO", "UART4_RX", "USART3_RX", "GPIO"]),
        new("PC12", 80, ["DCMI_D9", "DEBUG_TRACED3", "FMC_D6", "FMC_DA6", "I2C5_SMBA", "I2S3_SDO", "I2S6_CK", "LTDC_R6", "PSSI_D9", "SDMMC1_CK", "SPI3_MOSI", "SPI6_SCK", "TIM15_CH1", "UART5_TX", "USART3_CK", "GPIO"]),
        new("PD0", 81, ["DFSDM1_CKIN6", "FDCAN1_RX", "FMC_D2", "FMC_DA2", "LTDC_B1", "UART4_RX", "UART9_CTS", "GPIO"]),
        new("PD1", 82, ["DFSDM1_DATIN6", "FDCAN1_TX", "FMC_D3", "FMC_DA3", "UART4_TX", "GPIO"]),
        new("PD2", 83, ["DCMI_D11", "DEBUG_TRACED2", "FMC_D7", "FMC_DA7", "LTDC_B2", "LTDC_B7", "PSSI_D11", "SDMMC1_CMD", "TIM15_BKIN", "TIM3_ETR", "UART5_RX", "GPIO"]),
        new("PD3", 84, ["DCMI_D5", "DFSDM1_CKOUT", "FMC_CLK", "I2S2_CK", "LTDC_G7", "PSSI_D5", "SPI2_SCK", "USART2_CTS", "USART2_NSS", "GPIO"]),
        new("PD4", 85, ["FMC_NOE", "OCTOSPIM_P1_IO4", "USART2_DE", "USART2_RTS", "GPIO"]),
        new("PD5", 86, ["FMC_NWE", "OCTOSPIM_P1_IO5", "USART2_TX", "GPIO"]),
        new("PD6", 87, ["DCMI_D10", "DFSDM1_CKIN4", "DFSDM1_DATIN1", "FMC_NWAIT", "I2S3_SDO", "LTDC_B2", "OCTOSPIM_P1_IO6", "PSSI_D10", "SAI1_D1", "SAI1_SD_A", "SAI4_D1", "SAI4_SD_A", "SDMMC2_CK", "SPI3_MOSI", "USART2_RX", "GPIO"]),
        new("PD7", 88, ["DFSDM1_CKIN1", "DFSDM1_DATIN4", "FMC_NE1", "I2S1_SDO", "OCTOSPIM_P1_IO7", "SDMMC2_CMD", "SPDIFRX1_IN0", "SPI1_MOSI", "USART2_CK", "GPIO"]),
        new("PB3(JTDO/TRACESWO)", 89, ["CRS_SYNC", "DEBUG_JTDO-SWO", "I2S1_CK", "I2S3_CK", "I2S6_CK", "SDMMC2_D2", "SPI1_SCK", "SPI3_SCK", "SPI6_SCK", "TIM24_ETR", "TIM2_CH2", "UART7_RX", "GPIO"]),
        new("PB4(NJTRST)", 90, ["DEBUG_JTRST", "I2S1_SDI", "I2S2_WS", "I2S3_SDI", "I2S6_SDI", "SDMMC2_D3", "SPI1_MISO", "SPI2_NSS", "SPI3_MISO", "SPI6_MISO", "TIM16_BKIN", "TIM3_CH1", "UART7_TX", "GPIO"]),
        new("PB5", 91, ["DCMI_D10", "ETH_PPS_OUT", "FDCAN2_RX", "FMC_SDCKE1", "I2C1_SMBA", "I2C4_SMBA", "I2S1_SDO", "I2S3_SDO", "I2S6_SDO", "LTDC_B5", "PSSI_D10", "SPI1_MOSI", "SPI3_MOSI", "SPI6_MOSI", "TIM17_BKIN", "TIM3_CH2", "UART5_RX", "USB_OTG_HS_ULPI_D7", "GPIO"]),
        new("PB6", 92, ["CEC", "DCMI_D5", "DFSDM1_DATIN5", "FDCAN2_TX", "FMC_SDNE1", "I2C1_SCL", "I2C4_SCL", "LPUART1_TX", "OCTOSPIM_P1_NCS", "PSSI_D5", "TIM16_CH1N", "TIM4_CH1", "UART5_TX", "USART1_TX", "GPIO"]),
        new("PB7", 93, ["DCMI_VSYNC", "DFSDM1_CKIN5", "FMC_NL", "I2C1_SDA", "I2C4_SDA", "LPUART1_RX", "PSSI_RDY", "PWR_PVD_IN", "TIM17_CH1N", "TIM4_CH2", "USART1_RX", "GPIO"]),
        new("PB8", 95, ["DCMI_D6", "DFSDM1_CKIN7", "ETH_TXD3", "FDCAN1_RX", "I2C1_SCL", "I2C4_SCL", "LTDC_B6", "PSSI_D6", "SDMMC1_CKIN", "SDMMC1_D4", "SDMMC2_D4", "TIM16_CH1", "TIM4_CH3", "UART4_RX", "GPIO"]),
        new("PB9", 96, ["DAC1_EXTI9", "DCMI_D7", "DFSDM1_DATIN7", "FDCAN1_TX", "I2C1_SDA", "I2C4_SDA", "I2C4_SMBA", "I2S2_WS", "LTDC_B7", "PSSI_D7", "SDMMC1_CDIR", "SDMMC1_D5", "SDMMC2_D5", "SPI2_NSS", "TIM17_CH1", "TIM4_CH4", "UART4_TX", "GPIO"]),
        new("PE0", 97, ["DCMI_D2", "FMC_NBL0", "LPTIM1_ETR", "LPTIM2_ETR", "LTDC_R0", "PSSI_D2", "SAI4_MCLK_A", "TIM4_ETR", "UART8_RX", "GPIO"]),
        new("PE1", 98, ["DCMI_D3", "FMC_NBL1", "LPTIM1_IN2", "LTDC_R6", "PSSI_D3", "UART8_TX", "GPIO"]),
    ]);
    public static ST.STM32.STM32H7.ChipPin PE2 { get; } = Chip.GeneratedPin("PE2");
    public static ST.STM32.STM32H7.ChipPin PE3 { get; } = Chip.GeneratedPin("PE3");
    public static ST.STM32.STM32H7.ChipPin PE4 { get; } = Chip.GeneratedPin("PE4");
    public static ST.STM32.STM32H7.ChipPin PE5 { get; } = Chip.GeneratedPin("PE5");
    public static ST.STM32.STM32H7.ChipPin PE6 { get; } = Chip.GeneratedPin("PE6");
    public static ST.STM32.STM32H7.ChipPin PC13 { get; } = Chip.GeneratedPin("PC13");
    public static ST.STM32.STM32H7.ChipPin PC14_OSC32_IN { get; } = Chip.GeneratedPin("PC14-OSC32_IN");
    public static ST.STM32.STM32H7.ChipPin PC15_OSC32_OUT { get; } = Chip.GeneratedPin("PC15-OSC32_OUT");
    public static ST.STM32.STM32H7.ChipPin PH0_OSC_IN { get; } = Chip.GeneratedPin("PH0-OSC_IN");
    public static ST.STM32.STM32H7.ChipPin PH1_OSC_OUT { get; } = Chip.GeneratedPin("PH1-OSC_OUT");
    public static ST.STM32.STM32H7.ChipPin PC0 { get; } = Chip.GeneratedPin("PC0");
    public static ST.STM32.STM32H7.ChipPin PC1 { get; } = Chip.GeneratedPin("PC1");
    public static ST.STM32.STM32H7.ChipPin PC2_C { get; } = Chip.GeneratedPin("PC2_C");
    public static ST.STM32.STM32H7.ChipPin PC3_C { get; } = Chip.GeneratedPin("PC3_C");
    public static ST.STM32.STM32H7.ChipPin PA0 { get; } = Chip.GeneratedPin("PA0");
    public static ST.STM32.STM32H7.ChipPin PA1 { get; } = Chip.GeneratedPin("PA1");
    public static ST.STM32.STM32H7.ChipPin PA2 { get; } = Chip.GeneratedPin("PA2");
    public static ST.STM32.STM32H7.ChipPin PA3 { get; } = Chip.GeneratedPin("PA3");
    public static ST.STM32.STM32H7.ChipPin PA4 { get; } = Chip.GeneratedPin("PA4");
    public static ST.STM32.STM32H7.ChipPin PA5 { get; } = Chip.GeneratedPin("PA5");
    public static ST.STM32.STM32H7.ChipPin PA6 { get; } = Chip.GeneratedPin("PA6");
    public static ST.STM32.STM32H7.ChipPin PA7 { get; } = Chip.GeneratedPin("PA7");
    public static ST.STM32.STM32H7.ChipPin PC4 { get; } = Chip.GeneratedPin("PC4");
    public static ST.STM32.STM32H7.ChipPin PC5 { get; } = Chip.GeneratedPin("PC5");
    public static ST.STM32.STM32H7.ChipPin PB0 { get; } = Chip.GeneratedPin("PB0");
    public static ST.STM32.STM32H7.ChipPin PB1 { get; } = Chip.GeneratedPin("PB1");
    public static ST.STM32.STM32H7.ChipPin PB2 { get; } = Chip.GeneratedPin("PB2");
    public static ST.STM32.STM32H7.ChipPin PE7 { get; } = Chip.GeneratedPin("PE7");
    public static ST.STM32.STM32H7.ChipPin PE8 { get; } = Chip.GeneratedPin("PE8");
    public static ST.STM32.STM32H7.ChipPin PE9 { get; } = Chip.GeneratedPin("PE9");
    public static ST.STM32.STM32H7.ChipPin PE10 { get; } = Chip.GeneratedPin("PE10");
    public static ST.STM32.STM32H7.ChipPin PE11 { get; } = Chip.GeneratedPin("PE11");
    public static ST.STM32.STM32H7.ChipPin PE12 { get; } = Chip.GeneratedPin("PE12");
    public static ST.STM32.STM32H7.ChipPin PE13 { get; } = Chip.GeneratedPin("PE13");
    public static ST.STM32.STM32H7.ChipPin PE14 { get; } = Chip.GeneratedPin("PE14");
    public static ST.STM32.STM32H7.ChipPin PE15 { get; } = Chip.GeneratedPin("PE15");
    public static ST.STM32.STM32H7.ChipPin PB10 { get; } = Chip.GeneratedPin("PB10");
    public static ST.STM32.STM32H7.ChipPin PB11 { get; } = Chip.GeneratedPin("PB11");
    public static ST.STM32.STM32H7.ChipPin PB12 { get; } = Chip.GeneratedPin("PB12");
    public static ST.STM32.STM32H7.ChipPin PB13 { get; } = Chip.GeneratedPin("PB13");
    public static ST.STM32.STM32H7.ChipPin PB14 { get; } = Chip.GeneratedPin("PB14");
    public static ST.STM32.STM32H7.ChipPin PB15 { get; } = Chip.GeneratedPin("PB15");
    public static ST.STM32.STM32H7.ChipPin PD8 { get; } = Chip.GeneratedPin("PD8");
    public static ST.STM32.STM32H7.ChipPin PD9 { get; } = Chip.GeneratedPin("PD9");
    public static ST.STM32.STM32H7.ChipPin PD10 { get; } = Chip.GeneratedPin("PD10");
    public static ST.STM32.STM32H7.ChipPin PD11 { get; } = Chip.GeneratedPin("PD11");
    public static ST.STM32.STM32H7.ChipPin PD12 { get; } = Chip.GeneratedPin("PD12");
    public static ST.STM32.STM32H7.ChipPin PD13 { get; } = Chip.GeneratedPin("PD13");
    public static ST.STM32.STM32H7.ChipPin PD14 { get; } = Chip.GeneratedPin("PD14");
    public static ST.STM32.STM32H7.ChipPin PD15 { get; } = Chip.GeneratedPin("PD15");
    public static ST.STM32.STM32H7.ChipPin PC6 { get; } = Chip.GeneratedPin("PC6");
    public static ST.STM32.STM32H7.ChipPin PC7 { get; } = Chip.GeneratedPin("PC7");
    public static ST.STM32.STM32H7.ChipPin PC8 { get; } = Chip.GeneratedPin("PC8");
    public static ST.STM32.STM32H7.ChipPin PC9 { get; } = Chip.GeneratedPin("PC9");
    public static ST.STM32.STM32H7.ChipPin PA8 { get; } = Chip.GeneratedPin("PA8");
    public static ST.STM32.STM32H7.ChipPin PA9 { get; } = Chip.GeneratedPin("PA9");
    public static ST.STM32.STM32H7.ChipPin PA10 { get; } = Chip.GeneratedPin("PA10");
    public static ST.STM32.STM32H7.ChipPin PA11 { get; } = Chip.GeneratedPin("PA11");
    public static ST.STM32.STM32H7.ChipPin PA12 { get; } = Chip.GeneratedPin("PA12");
    public static ST.STM32.STM32H7.ChipPin PA13_JTMS_SWDIO_ { get; } = Chip.GeneratedPin("PA13(JTMS/SWDIO)");
    public static ST.STM32.STM32H7.ChipPin PA14_JTCK_SWCLK_ { get; } = Chip.GeneratedPin("PA14(JTCK/SWCLK)");
    public static ST.STM32.STM32H7.ChipPin PA15_JTDI_ { get; } = Chip.GeneratedPin("PA15(JTDI)");
    public static ST.STM32.STM32H7.ChipPin PC10 { get; } = Chip.GeneratedPin("PC10");
    public static ST.STM32.STM32H7.ChipPin PC11 { get; } = Chip.GeneratedPin("PC11");
    public static ST.STM32.STM32H7.ChipPin PC12 { get; } = Chip.GeneratedPin("PC12");
    public static ST.STM32.STM32H7.ChipPin PD0 { get; } = Chip.GeneratedPin("PD0");
    public static ST.STM32.STM32H7.ChipPin PD1 { get; } = Chip.GeneratedPin("PD1");
    public static ST.STM32.STM32H7.ChipPin PD2 { get; } = Chip.GeneratedPin("PD2");
    public static ST.STM32.STM32H7.ChipPin PD3 { get; } = Chip.GeneratedPin("PD3");
    public static ST.STM32.STM32H7.ChipPin PD4 { get; } = Chip.GeneratedPin("PD4");
    public static ST.STM32.STM32H7.ChipPin PD5 { get; } = Chip.GeneratedPin("PD5");
    public static ST.STM32.STM32H7.ChipPin PD6 { get; } = Chip.GeneratedPin("PD6");
    public static ST.STM32.STM32H7.ChipPin PD7 { get; } = Chip.GeneratedPin("PD7");
    public static ST.STM32.STM32H7.ChipPin PB3_JTDO_TRACESWO_ { get; } = Chip.GeneratedPin("PB3(JTDO/TRACESWO)");
    public static ST.STM32.STM32H7.ChipPin PB4_NJTRST_ { get; } = Chip.GeneratedPin("PB4(NJTRST)");
    public static ST.STM32.STM32H7.ChipPin PB5 { get; } = Chip.GeneratedPin("PB5");
    public static ST.STM32.STM32H7.ChipPin PB6 { get; } = Chip.GeneratedPin("PB6");
    public static ST.STM32.STM32H7.ChipPin PB7 { get; } = Chip.GeneratedPin("PB7");
    public static ST.STM32.STM32H7.ChipPin PB8 { get; } = Chip.GeneratedPin("PB8");
    public static ST.STM32.STM32H7.ChipPin PB9 { get; } = Chip.GeneratedPin("PB9");
    public static ST.STM32.STM32H7.ChipPin PE0 { get; } = Chip.GeneratedPin("PE0");
    public static ST.STM32.STM32H7.ChipPin PE1 { get; } = Chip.GeneratedPin("PE1");
}
public static class STM32H723ZGT6
{
    public static ST.STM32.STM32H7.PartSelection Chip { get; } = new("STM32H723ZGT6", "LQFP144", "STM32H723ZGTx.xml", "289DC09CBCD64209D7E3D44D0265057EAEF079AE167724372D3893B3A93B0242",
    [
        new("PE2", 1, ["DEBUG_TRACECLK", "ETH_TXD3", "FMC_A23", "OCTOSPIM_P1_IO2", "SAI1_CK1", "SAI1_MCLK_A", "SAI4_CK1", "SAI4_MCLK_A", "SPI4_SCK", "USART10_RX", "GPIO"]),
        new("PE3", 2, ["DEBUG_TRACED0", "FMC_A19", "SAI1_SD_B", "SAI4_SD_B", "TIM15_BKIN", "USART10_TX", "GPIO"]),
        new("PE4", 3, ["DCMI_D4", "DEBUG_TRACED1", "DFSDM1_DATIN3", "FMC_A20", "LTDC_B0", "PSSI_D4", "SAI1_D2", "SAI1_FS_A", "SAI4_D2", "SAI4_FS_A", "SPI4_NSS", "TIM15_CH1N", "GPIO"]),
        new("PE5", 4, ["DCMI_D6", "DEBUG_TRACED2", "DFSDM1_CKIN3", "FMC_A21", "LTDC_G0", "PSSI_D6", "SAI1_CK2", "SAI1_SCK_A", "SAI4_CK2", "SAI4_SCK_A", "SPI4_MISO", "TIM15_CH1", "GPIO"]),
        new("PE6", 5, ["DCMI_D7", "DEBUG_TRACED3", "FMC_A22", "LTDC_G1", "PSSI_D7", "SAI1_D1", "SAI1_SD_A", "SAI4_D1", "SAI4_MCLK_B", "SAI4_SD_A", "SPI4_MOSI", "TIM15_CH2", "TIM1_BKIN2", "TIM1_BKIN2_COMP1", "TIM1_BKIN2_COMP2", "GPIO"]),
        new("PC13", 7, ["PWR_WKUP4", "RTC_OUT_ALARM", "RTC_OUT_CALIB", "RTC_TAMP1", "RTC_TS", "GPIO"]),
        new("PC14-OSC32_IN", 8, ["RCC_OSC32_IN", "GPIO"]),
        new("PC15-OSC32_OUT", 9, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "RCC_OSC32_OUT", "GPIO"]),
        new("PF0", 10, ["FMC_A0", "I2C2_SDA", "I2C5_SDA", "OCTOSPIM_P2_IO0", "TIM23_CH1", "GPIO"]),
        new("PF1", 11, ["FMC_A1", "I2C2_SCL", "I2C5_SCL", "OCTOSPIM_P2_IO1", "TIM23_CH2", "GPIO"]),
        new("PF2", 12, ["FMC_A2", "I2C2_SMBA", "I2C5_SMBA", "OCTOSPIM_P2_IO2", "TIM23_CH3", "GPIO"]),
        new("PF3", 13, ["ADC3_INP5", "FMC_A3", "OCTOSPIM_P2_IO3", "TIM23_CH4", "GPIO"]),
        new("PF4", 14, ["ADC3_INN5", "ADC3_INP9", "FMC_A4", "OCTOSPIM_P2_CLK", "GPIO"]),
        new("PF5", 15, ["ADC3_INP4", "FMC_A5", "OCTOSPIM_P2_NCLK", "GPIO"]),
        new("PF6", 18, ["ADC3_INN4", "ADC3_INP8", "FDCAN3_RX", "OCTOSPIM_P1_IO3", "SAI1_SD_B", "SAI4_SD_B", "SPI5_NSS", "TIM16_CH1", "TIM23_CH1", "UART7_RX", "GPIO"]),
        new("PF7", 19, ["ADC3_INP3", "FDCAN3_TX", "OCTOSPIM_P1_IO2", "SAI1_MCLK_B", "SAI4_MCLK_B", "SPI5_SCK", "TIM17_CH1", "TIM23_CH2", "UART7_TX", "GPIO"]),
        new("PF8", 20, ["ADC3_INN3", "ADC3_INP7", "OCTOSPIM_P1_IO0", "SAI1_SCK_B", "SAI4_SCK_B", "SPI5_MISO", "TIM13_CH1", "TIM16_CH1N", "TIM23_CH3", "UART7_DE", "UART7_RTS", "GPIO"]),
        new("PF9", 21, ["ADC3_INP2", "DAC1_EXTI9", "OCTOSPIM_P1_IO1", "SAI1_FS_B", "SAI4_FS_B", "SPI5_MOSI", "TIM14_CH1", "TIM17_CH1N", "TIM23_CH4", "UART7_CTS", "GPIO"]),
        new("PF10", 22, ["ADC3_INN2", "ADC3_INP6", "DCMI_D11", "LTDC_DE", "OCTOSPIM_P1_CLK", "PSSI_D11", "PSSI_D15", "SAI1_D3", "SAI4_D3", "TIM16_BKIN", "GPIO"]),
        new("PH0-OSC_IN", 23, ["RCC_OSC_IN", "GPIO"]),
        new("PH1-OSC_OUT", 24, ["RCC_OSC_OUT", "GPIO"]),
        new("PC0", 26, ["ADC1_INP10", "ADC2_INP10", "ADC3_INP10", "DFSDM1_CKIN0", "DFSDM1_DATIN4", "FMC_A25", "FMC_D12", "FMC_DA12", "FMC_SDNWE", "LTDC_G2", "LTDC_R5", "SAI4_FS_B", "USB_OTG_HS_ULPI_STP", "GPIO"]),
        new("PC1", 27, ["ADC1_INN10", "ADC1_INP11", "ADC2_INN10", "ADC2_INP11", "ADC3_INN10", "ADC3_INP11", "DEBUG_TRACED0", "DFSDM1_CKIN4", "DFSDM1_DATIN0", "ETH_MDC", "I2S2_SDO", "LTDC_G5", "MDIOS_MDC", "OCTOSPIM_P1_IO4", "PWR_WKUP6", "RTC_TAMP3", "SAI1_D1", "SAI1_SD_A", "SAI4_D1", "SAI4_SD_A", "SDMMC2_CK", "SPI2_MOSI", "GPIO"]),
        new("PC2_C", 28, ["ADC3_INN1", "ADC3_INP0", "DFSDM1_CKIN1", "DFSDM1_CKOUT", "ETH_TXD2", "FMC_SDNE0", "I2S2_SDI", "OCTOSPIM_P1_IO2", "OCTOSPIM_P1_IO5", "PWR_CSTOP", "SPI2_MISO", "USB_OTG_HS_ULPI_DIR", "GPIO"]),
        new("PC3_C", 29, ["ADC3_INP1", "DFSDM1_DATIN1", "ETH_TX_CLK", "FMC_SDCKE0", "I2S2_SDO", "OCTOSPIM_P1_IO0", "OCTOSPIM_P1_IO6", "PWR_CSLEEP", "SPI2_MOSI", "USB_OTG_HS_ULPI_NXT", "GPIO"]),
        new("PA0", 34, ["ADC1_INP16", "ETH_CRS", "FMC_A19", "I2S6_WS", "PWR_WKUP1", "SAI4_SD_B", "SDMMC2_CMD", "SPI6_NSS", "TIM15_BKIN", "TIM2_CH1", "TIM2_ETR", "TIM5_CH1", "TIM8_ETR", "UART4_TX", "USART2_CTS", "USART2_NSS", "GPIO"]),
        new("PA1", 35, ["ADC1_INN16", "ADC1_INP17", "ETH_REF_CLK", "ETH_RX_CLK", "LPTIM3_OUT", "LTDC_R2", "OCTOSPIM_P1_DQS", "OCTOSPIM_P1_IO3", "SAI4_MCLK_B", "TIM15_CH1N", "TIM2_CH2", "TIM5_CH2", "UART4_RX", "USART2_DE", "USART2_RTS", "GPIO"]),
        new("PA2", 36, ["ADC1_INP14", "ADC2_INP14", "ETH_MDIO", "LPTIM4_OUT", "LTDC_R1", "MDIOS_MDIO", "OCTOSPIM_P1_IO0", "PWR_WKUP2", "SAI4_SCK_B", "TIM15_CH1", "TIM2_CH3", "TIM5_CH3", "USART2_TX", "GPIO"]),
        new("PA3", 37, ["ADC1_INP15", "ADC2_INP15", "ETH_COL", "I2S6_MCK", "LPTIM5_OUT", "LTDC_B2", "LTDC_B5", "OCTOSPIM_P1_CLK", "OCTOSPIM_P1_IO2", "TIM15_CH2", "TIM2_CH4", "TIM5_CH4", "USART2_RX", "USB_OTG_HS_ULPI_D0", "GPIO"]),
        new("PA4", 40, ["ADC1_INP18", "ADC2_INP18", "DAC1_OUT1", "DCMI_HSYNC", "FMC_D8", "FMC_DA8", "I2S1_WS", "I2S3_WS", "I2S6_WS", "LTDC_VSYNC", "PSSI_DE", "SPI1_NSS", "SPI3_NSS", "SPI6_NSS", "TIM5_ETR", "USART2_CK", "GPIO"]),
        new("PA5", 41, ["ADC1_INN18", "ADC1_INP19", "ADC2_INN18", "ADC2_INP19", "DAC1_OUT2", "FMC_D9", "FMC_DA9", "I2S1_CK", "I2S6_CK", "LTDC_R4", "PSSI_D14", "PWR_NDSTOP2", "SPI1_SCK", "SPI6_SCK", "TIM2_CH1", "TIM2_ETR", "TIM8_CH1N", "USB_OTG_HS_ULPI_CK", "GPIO"]),
        new("PA6", 42, ["ADC1_INP3", "ADC2_INP3", "DCMI_PIXCLK", "I2S1_SDI", "I2S6_SDI", "LTDC_G2", "MDIOS_MDC", "OCTOSPIM_P1_IO3", "PSSI_PDCK", "SPI1_MISO", "SPI6_MISO", "TIM13_CH1", "TIM1_BKIN", "TIM1_BKIN_COMP1", "TIM1_BKIN_COMP2", "TIM3_CH1", "TIM8_BKIN", "TIM8_BKIN_COMP1", "TIM8_BKIN_COMP2", "GPIO"]),
        new("PA7", 43, ["ADC1_INN3", "ADC1_INP7", "ADC2_INN3", "ADC2_INP7", "ETH_CRS_DV", "ETH_RX_DV", "FMC_SDNWE", "I2S1_SDO", "I2S6_SDO", "LTDC_VSYNC", "OCTOSPIM_P1_IO2", "OPAMP1_VINM", "SPI1_MOSI", "SPI6_MOSI", "TIM14_CH1", "TIM1_CH1N", "TIM3_CH2", "TIM8_CH1N", "GPIO"]),
        new("PC4", 44, ["ADC1_INP4", "ADC2_INP4", "COMP1_INM", "DFSDM1_CKIN2", "ETH_RXD0", "FMC_A22", "FMC_SDNE0", "I2S1_MCK", "LTDC_R7", "OPAMP1_VOUT", "SDMMC2_CKIN", "SPDIFRX1_IN2", "GPIO"]),
        new("PC5", 45, ["ADC1_INN4", "ADC1_INP8", "ADC2_INN4", "ADC2_INP8", "COMP1_OUT", "DFSDM1_DATIN2", "ETH_RXD1", "FMC_SDCKE0", "LTDC_DE", "OCTOSPIM_P1_DQS", "OPAMP1_VINM", "PSSI_D15", "SAI1_D3", "SAI4_D3", "SPDIFRX1_IN3", "GPIO"]),
        new("PB0", 46, ["ADC1_INN5", "ADC1_INP9", "ADC2_INN5", "ADC2_INP9", "COMP1_INP", "DFSDM1_CKOUT", "ETH_RXD2", "LTDC_G1", "LTDC_R3", "OCTOSPIM_P1_IO1", "OPAMP1_VINP", "TIM1_CH2N", "TIM3_CH3", "TIM8_CH2N", "UART4_CTS", "USB_OTG_HS_ULPI_D1", "GPIO"]),
        new("PB1", 47, ["ADC1_INP5", "ADC2_INP5", "COMP1_INM", "DFSDM1_DATIN1", "ETH_RXD3", "LTDC_G0", "LTDC_R6", "OCTOSPIM_P1_IO0", "TIM1_CH3N", "TIM3_CH4", "TIM8_CH3N", "USB_OTG_HS_ULPI_D2", "GPIO"]),
        new("PB2", 48, ["COMP1_INP", "DFSDM1_CKIN1", "ETH_TX_ER", "I2S3_SDO", "OCTOSPIM_P1_CLK", "OCTOSPIM_P1_DQS", "RTC_OUT_ALARM", "RTC_OUT_CALIB", "SAI1_D1", "SAI1_SD_A", "SAI4_D1", "SAI4_SD_A", "SPI3_MOSI", "TIM23_ETR", "GPIO"]),
        new("PF11", 49, ["ADC1_EXTI11", "ADC1_INP2", "ADC2_EXTI11", "ADC3_EXTI11", "DCMI_D12", "FMC_SDNRAS", "OCTOSPIM_P1_NCLK", "PSSI_D12", "SAI4_SD_B", "SPI5_MOSI", "TIM24_CH1", "GPIO"]),
        new("PF12", 50, ["ADC1_INN2", "ADC1_INP6", "FMC_A6", "OCTOSPIM_P2_DQS", "TIM24_CH2", "GPIO"]),
        new("PF13", 53, ["ADC2_INP2", "DFSDM1_DATIN6", "FMC_A7", "I2C4_SMBA", "TIM24_CH3", "GPIO"]),
        new("PF14", 54, ["ADC2_INN2", "ADC2_INP6", "DFSDM1_CKIN6", "FMC_A8", "I2C4_SCL", "TIM24_CH4", "GPIO"]),
        new("PF15", 55, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "FMC_A9", "I2C4_SDA", "GPIO"]),
        new("PG0", 56, ["FMC_A10", "OCTOSPIM_P2_IO4", "UART9_RX", "GPIO"]),
        new("PG1", 57, ["FMC_A11", "OCTOSPIM_P2_IO5", "OPAMP2_VINM", "UART9_TX", "GPIO"]),
        new("PE7", 58, ["COMP2_INM", "DFSDM1_DATIN2", "FMC_D4", "FMC_DA4", "OCTOSPIM_P1_IO4", "OPAMP2_VOUT", "TIM1_ETR", "UART7_RX", "GPIO"]),
        new("PE8", 59, ["COMP2_OUT", "DFSDM1_CKIN2", "FMC_D5", "FMC_DA5", "OCTOSPIM_P1_IO5", "OPAMP2_VINM", "TIM1_CH1N", "UART7_TX", "GPIO"]),
        new("PE9", 60, ["COMP2_INP", "DAC1_EXTI9", "DFSDM1_CKOUT", "FMC_D6", "FMC_DA6", "OCTOSPIM_P1_IO6", "OPAMP2_VINP", "TIM1_CH1", "UART7_DE", "UART7_RTS", "GPIO"]),
        new("PE10", 63, ["COMP2_INM", "DFSDM1_DATIN4", "FMC_D7", "FMC_DA7", "OCTOSPIM_P1_IO7", "TIM1_CH2N", "UART7_CTS", "GPIO"]),
        new("PE11", 64, ["ADC1_EXTI11", "ADC2_EXTI11", "ADC3_EXTI11", "COMP2_INP", "DFSDM1_CKIN4", "FMC_D8", "FMC_DA8", "LTDC_G3", "OCTOSPIM_P1_NCS", "SAI4_SD_B", "SPI4_NSS", "TIM1_CH2", "GPIO"]),
        new("PE12", 65, ["COMP1_OUT", "DFSDM1_DATIN5", "FMC_D9", "FMC_DA9", "LTDC_B4", "SAI4_SCK_B", "SPI4_SCK", "TIM1_CH3N", "GPIO"]),
        new("PE13", 66, ["COMP2_OUT", "DFSDM1_CKIN5", "FMC_D10", "FMC_DA10", "LTDC_DE", "SAI4_FS_B", "SPI4_MISO", "TIM1_CH3", "GPIO"]),
        new("PE14", 67, ["FMC_D11", "FMC_DA11", "LTDC_CLK", "SAI4_MCLK_B", "SPI4_MOSI", "TIM1_CH4", "GPIO"]),
        new("PE15", 68, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "FMC_D12", "FMC_DA12", "LTDC_R7", "TIM1_BKIN", "TIM1_BKIN_COMP1", "TIM1_BKIN_COMP2", "USART10_CK", "GPIO"]),
        new("PB10", 69, ["DFSDM1_DATIN7", "ETH_RX_ER", "I2C2_SCL", "I2S2_CK", "LPTIM2_IN1", "LTDC_G4", "OCTOSPIM_P1_NCS", "SPI2_SCK", "TIM2_CH3", "USART3_TX", "USB_OTG_HS_ULPI_D3", "GPIO"]),
        new("PB11", 70, ["ADC1_EXTI11", "ADC2_EXTI11", "ADC3_EXTI11", "DFSDM1_CKIN7", "ETH_TX_EN", "I2C2_SDA", "LPTIM2_ETR", "LTDC_G5", "TIM2_CH4", "USART3_RX", "USB_OTG_HS_ULPI_D4", "GPIO"]),
        new("PB12", 73, ["DFSDM1_DATIN1", "ETH_TXD0", "FDCAN2_RX", "I2C2_SMBA", "I2S2_WS", "OCTOSPIM_P1_IO0", "OCTOSPIM_P1_NCLK", "SPI2_NSS", "TIM1_BKIN", "TIM1_BKIN_COMP1", "TIM1_BKIN_COMP2", "UART5_RX", "USART3_CK", "USB_OTG_HS_ULPI_D5", "GPIO"]),
        new("PB13", 74, ["DCMI_D2", "DFSDM1_CKIN1", "ETH_TXD1", "FDCAN2_TX", "I2S2_CK", "LPTIM2_OUT", "OCTOSPIM_P1_IO2", "PSSI_D2", "SDMMC1_D0", "SPI2_SCK", "TIM1_CH1N", "UART5_TX", "USART3_CTS", "USART3_NSS", "USB_OTG_HS_ULPI_D6", "GPIO"]),
        new("PB14", 75, ["DFSDM1_DATIN2", "FMC_D10", "FMC_DA10", "I2S2_SDI", "LTDC_CLK", "SDMMC2_D0", "SPI2_MISO", "TIM12_CH1", "TIM1_CH2N", "TIM8_CH2N", "UART4_DE", "UART4_RTS", "USART1_TX", "USART3_DE", "USART3_RTS", "GPIO"]),
        new("PB15", 76, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "DFSDM1_CKIN2", "FMC_D11", "FMC_DA11", "I2S2_SDO", "LTDC_G7", "RTC_REFIN", "SDMMC2_D1", "SPI2_MOSI", "TIM12_CH2", "TIM1_CH3N", "TIM8_CH3N", "UART4_CTS", "USART1_RX", "GPIO"]),
        new("PD8", 77, ["DFSDM1_CKIN3", "FMC_D13", "FMC_DA13", "SPDIFRX1_IN1", "USART3_TX", "GPIO"]),
        new("PD9", 78, ["DAC1_EXTI9", "DFSDM1_DATIN3", "FMC_D14", "FMC_DA14", "USART3_RX", "GPIO"]),
        new("PD10", 79, ["DFSDM1_CKOUT", "FMC_D15", "FMC_DA15", "LTDC_B3", "USART3_CK", "GPIO"]),
        new("PD11", 80, ["ADC1_EXTI11", "ADC2_EXTI11", "ADC3_EXTI11", "FMC_A16", "FMC_CLE", "I2C4_SMBA", "LPTIM2_IN2", "OCTOSPIM_P1_IO0", "SAI4_SD_A", "USART3_CTS", "USART3_NSS", "GPIO"]),
        new("PD12", 81, ["DCMI_D12", "FDCAN3_RX", "FMC_A17", "FMC_ALE", "I2C4_SCL", "LPTIM1_IN1", "LPTIM2_IN1", "OCTOSPIM_P1_IO1", "PSSI_D12", "SAI4_FS_A", "TIM4_CH1", "USART3_DE", "USART3_RTS", "GPIO"]),
        new("PD13", 82, ["DCMI_D13", "FDCAN3_TX", "FMC_A18", "I2C4_SDA", "LPTIM1_OUT", "OCTOSPIM_P1_IO3", "PSSI_D13", "SAI4_SCK_A", "TIM4_CH2", "UART9_DE", "UART9_RTS", "GPIO"]),
        new("PD14", 85, ["FMC_D0", "FMC_DA0", "TIM4_CH3", "UART8_CTS", "UART9_RX", "GPIO"]),
        new("PD15", 86, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "FMC_D1", "FMC_DA1", "TIM4_CH4", "UART8_DE", "UART8_RTS", "UART9_TX", "GPIO"]),
        new("PG2", 87, ["FMC_A12", "TIM24_ETR", "TIM8_BKIN", "TIM8_BKIN_COMP1", "TIM8_BKIN_COMP2", "GPIO"]),
        new("PG3", 88, ["FMC_A13", "TIM23_ETR", "TIM8_BKIN2", "TIM8_BKIN2_COMP1", "TIM8_BKIN2_COMP2", "GPIO"]),
        new("PG4", 89, ["FMC_A14", "FMC_BA0", "TIM1_BKIN2", "TIM1_BKIN2_COMP1", "TIM1_BKIN2_COMP2", "GPIO"]),
        new("PG5", 90, ["FMC_A15", "FMC_BA1", "TIM1_ETR", "GPIO"]),
        new("PG6", 91, ["DCMI_D12", "FMC_NE3", "LTDC_R7", "OCTOSPIM_P1_NCS", "PSSI_D12", "TIM17_BKIN", "GPIO"]),
        new("PG7", 92, ["DCMI_D13", "FMC_INT", "LTDC_CLK", "OCTOSPIM_P2_DQS", "PSSI_D13", "SAI1_MCLK_A", "USART6_CK", "GPIO"]),
        new("PG8", 93, ["ETH_PPS_OUT", "FMC_SDCLK", "I2S6_WS", "LTDC_G7", "SPDIFRX1_IN2", "SPI6_NSS", "TIM8_ETR", "USART6_DE", "USART6_RTS", "GPIO"]),
        new("PC6", 96, ["DCMI_D0", "DFSDM1_CKIN3", "FMC_NWAIT", "I2S2_MCK", "LTDC_HSYNC", "PSSI_D0", "SDMMC1_D0DIR", "SDMMC1_D6", "SDMMC2_D6", "SWPMI1_IO", "TIM3_CH1", "TIM8_CH1", "USART6_TX", "GPIO"]),
        new("PC7", 97, ["DCMI_D1", "DEBUG_TRGIO", "DFSDM1_DATIN3", "FMC_NE1", "I2S3_MCK", "LTDC_G6", "PSSI_D1", "SDMMC1_D123DIR", "SDMMC1_D7", "SDMMC2_D7", "SWPMI1_TX", "TIM3_CH2", "TIM8_CH2", "USART6_RX", "GPIO"]),
        new("PC8", 98, ["DCMI_D2", "DEBUG_TRACED1", "FMC_INT", "FMC_NCE", "FMC_NE2", "PSSI_D2", "SDMMC1_D0", "SWPMI1_RX", "TIM3_CH3", "TIM8_CH3", "UART5_DE", "UART5_RTS", "USART6_CK", "GPIO"]),
        new("PC9", 99, ["DAC1_EXTI9", "DCMI_D3", "I2C3_SDA", "I2C5_SDA", "I2S_CKIN", "LTDC_B2", "LTDC_G3", "OCTOSPIM_P1_IO0", "PSSI_D3", "RCC_MCO_2", "SDMMC1_D1", "SWPMI1_SUSPEND", "TIM3_CH4", "TIM8_CH4", "UART5_CTS", "GPIO"]),
        new("PA8", 100, ["I2C3_SCL", "I2C5_SCL", "LTDC_B3", "LTDC_R6", "RCC_MCO_1", "TIM1_CH1", "TIM8_BKIN2", "TIM8_BKIN2_COMP1", "TIM8_BKIN2_COMP2", "UART7_RX", "USART1_CK", "USB_OTG_HS_SOF", "GPIO"]),
        new("PA9", 101, ["DAC1_EXTI9", "DCMI_D0", "ETH_TX_ER", "I2C3_SMBA", "I2C5_SMBA", "I2S2_CK", "LPUART1_TX", "LTDC_R5", "PSSI_D0", "SPI2_SCK", "TIM1_CH2", "USART1_TX", "USB_OTG_HS_VBUS", "GPIO"]),
        new("PA10", 102, ["DCMI_D1", "LPUART1_RX", "LTDC_B1", "LTDC_B4", "MDIOS_MDIO", "PSSI_D1", "TIM1_CH3", "USART1_RX", "USB_OTG_HS_ID", "GPIO"]),
        new("PA11", 103, ["ADC1_EXTI11", "ADC2_EXTI11", "ADC3_EXTI11", "FDCAN1_RX", "I2S2_WS", "LPUART1_CTS", "LTDC_R4", "SPI2_NSS", "TIM1_CH4", "UART4_RX", "USART1_CTS", "USART1_NSS", "USB_OTG_HS_DM", "GPIO"]),
        new("PA12", 104, ["FDCAN1_TX", "I2S2_CK", "LPUART1_DE", "LPUART1_RTS", "LTDC_R5", "SAI4_FS_B", "SPI2_SCK", "TIM1_BKIN2", "TIM1_ETR", "UART4_TX", "USART1_DE", "USART1_RTS", "USB_OTG_HS_DP", "GPIO"]),
        new("PA13(JTMS/SWDIO)", 105, ["DEBUG_JTMS-SWDIO", "GPIO"]),
        new("PA14(JTCK/SWCLK)", 109, ["DEBUG_JTCK-SWCLK", "GPIO"]),
        new("PA15(JTDI)", 110, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "CEC", "DEBUG_JTDI", "I2S1_WS", "I2S3_WS", "I2S6_WS", "LTDC_B6", "LTDC_R3", "SPI1_NSS", "SPI3_NSS", "SPI6_NSS", "TIM2_CH1", "TIM2_ETR", "UART4_DE", "UART4_RTS", "UART7_TX", "GPIO"]),
        new("PC10", 111, ["DCMI_D8", "DFSDM1_CKIN5", "I2C5_SDA", "I2S3_CK", "LTDC_B1", "LTDC_R2", "OCTOSPIM_P1_IO1", "PSSI_D8", "SDMMC1_D2", "SPI3_SCK", "SWPMI1_RX", "UART4_TX", "USART3_TX", "GPIO"]),
        new("PC11", 112, ["ADC1_EXTI11", "ADC2_EXTI11", "ADC3_EXTI11", "DCMI_D4", "DFSDM1_DATIN5", "I2C5_SCL", "I2S3_SDI", "LTDC_B4", "OCTOSPIM_P1_NCS", "PSSI_D4", "SDMMC1_D3", "SPI3_MISO", "UART4_RX", "USART3_RX", "GPIO"]),
        new("PC12", 113, ["DCMI_D9", "DEBUG_TRACED3", "FMC_D6", "FMC_DA6", "I2C5_SMBA", "I2S3_SDO", "I2S6_CK", "LTDC_R6", "PSSI_D9", "SDMMC1_CK", "SPI3_MOSI", "SPI6_SCK", "TIM15_CH1", "UART5_TX", "USART3_CK", "GPIO"]),
        new("PD0", 114, ["DFSDM1_CKIN6", "FDCAN1_RX", "FMC_D2", "FMC_DA2", "LTDC_B1", "UART4_RX", "UART9_CTS", "GPIO"]),
        new("PD1", 115, ["DFSDM1_DATIN6", "FDCAN1_TX", "FMC_D3", "FMC_DA3", "UART4_TX", "GPIO"]),
        new("PD2", 116, ["DCMI_D11", "DEBUG_TRACED2", "FMC_D7", "FMC_DA7", "LTDC_B2", "LTDC_B7", "PSSI_D11", "SDMMC1_CMD", "TIM15_BKIN", "TIM3_ETR", "UART5_RX", "GPIO"]),
        new("PD3", 117, ["DCMI_D5", "DFSDM1_CKOUT", "FMC_CLK", "I2S2_CK", "LTDC_G7", "PSSI_D5", "SPI2_SCK", "USART2_CTS", "USART2_NSS", "GPIO"]),
        new("PD4", 118, ["FMC_NOE", "OCTOSPIM_P1_IO4", "USART2_DE", "USART2_RTS", "GPIO"]),
        new("PD5", 119, ["FMC_NWE", "OCTOSPIM_P1_IO5", "USART2_TX", "GPIO"]),
        new("PD6", 122, ["DCMI_D10", "DFSDM1_CKIN4", "DFSDM1_DATIN1", "FMC_NWAIT", "I2S3_SDO", "LTDC_B2", "OCTOSPIM_P1_IO6", "PSSI_D10", "SAI1_D1", "SAI1_SD_A", "SAI4_D1", "SAI4_SD_A", "SDMMC2_CK", "SPI3_MOSI", "USART2_RX", "GPIO"]),
        new("PD7", 123, ["DFSDM1_CKIN1", "DFSDM1_DATIN4", "FMC_NE1", "I2S1_SDO", "OCTOSPIM_P1_IO7", "SDMMC2_CMD", "SPDIFRX1_IN0", "SPI1_MOSI", "USART2_CK", "GPIO"]),
        new("PG9", 124, ["DAC1_EXTI9", "DCMI_VSYNC", "FDCAN3_TX", "FMC_NCE", "FMC_NE2", "I2S1_SDI", "OCTOSPIM_P1_IO6", "PSSI_RDY", "SAI4_FS_B", "SDMMC2_D0", "SPDIFRX1_IN3", "SPI1_MISO", "USART6_RX", "GPIO"]),
        new("PG10", 125, ["DCMI_D2", "FDCAN3_RX", "FMC_NE3", "I2S1_WS", "LTDC_B2", "LTDC_G3", "OCTOSPIM_P2_IO6", "PSSI_D2", "SAI4_SD_B", "SDMMC2_D1", "SPI1_NSS", "GPIO"]),
        new("PG11", 126, ["ADC1_EXTI11", "ADC2_EXTI11", "ADC3_EXTI11", "DCMI_D3", "ETH_TX_EN", "I2S1_CK", "LPTIM1_IN2", "LTDC_B3", "OCTOSPIM_P2_IO7", "PSSI_D3", "SDMMC2_D2", "SPDIFRX1_IN0", "SPI1_SCK", "USART10_RX", "GPIO"]),
        new("PG12", 127, ["ETH_TXD1", "FMC_NE4", "I2S6_SDI", "LPTIM1_IN1", "LTDC_B1", "LTDC_B4", "OCTOSPIM_P2_NCS", "SDMMC2_D3", "SPDIFRX1_IN1", "SPI6_MISO", "TIM23_CH1", "USART10_TX", "USART6_DE", "USART6_RTS", "GPIO"]),
        new("PG13", 128, ["DEBUG_TRACED0", "ETH_TXD0", "FMC_A24", "I2S6_CK", "LPTIM1_OUT", "LTDC_R0", "SDMMC2_D6", "SPI6_SCK", "TIM23_CH2", "USART10_CTS", "USART10_NSS", "USART6_CTS", "USART6_NSS", "GPIO"]),
        new("PG14", 129, ["DEBUG_TRACED1", "ETH_TXD1", "FMC_A25", "I2S6_SDO", "LPTIM1_ETR", "LTDC_B0", "OCTOSPIM_P1_IO7", "SDMMC2_D7", "SPI6_MOSI", "TIM23_CH3", "USART10_DE", "USART10_RTS", "USART6_TX", "GPIO"]),
        new("PG15", 132, ["ADC1_EXTI15", "ADC2_EXTI15", "ADC3_EXTI15", "DCMI_D13", "FMC_SDNCAS", "OCTOSPIM_P2_DQS", "PSSI_D13", "USART10_CK", "USART6_CTS", "USART6_NSS", "GPIO"]),
        new("PB3(JTDO/TRACESWO)", 133, ["CRS_SYNC", "DEBUG_JTDO-SWO", "I2S1_CK", "I2S3_CK", "I2S6_CK", "SDMMC2_D2", "SPI1_SCK", "SPI3_SCK", "SPI6_SCK", "TIM24_ETR", "TIM2_CH2", "UART7_RX", "GPIO"]),
        new("PB4(NJTRST)", 134, ["DEBUG_JTRST", "I2S1_SDI", "I2S2_WS", "I2S3_SDI", "I2S6_SDI", "SDMMC2_D3", "SPI1_MISO", "SPI2_NSS", "SPI3_MISO", "SPI6_MISO", "TIM16_BKIN", "TIM3_CH1", "UART7_TX", "GPIO"]),
        new("PB5", 135, ["DCMI_D10", "ETH_PPS_OUT", "FDCAN2_RX", "FMC_SDCKE1", "I2C1_SMBA", "I2C4_SMBA", "I2S1_SDO", "I2S3_SDO", "I2S6_SDO", "LTDC_B5", "PSSI_D10", "SPI1_MOSI", "SPI3_MOSI", "SPI6_MOSI", "TIM17_BKIN", "TIM3_CH2", "UART5_RX", "USB_OTG_HS_ULPI_D7", "GPIO"]),
        new("PB6", 136, ["CEC", "DCMI_D5", "DFSDM1_DATIN5", "FDCAN2_TX", "FMC_SDNE1", "I2C1_SCL", "I2C4_SCL", "LPUART1_TX", "OCTOSPIM_P1_NCS", "PSSI_D5", "TIM16_CH1N", "TIM4_CH1", "UART5_TX", "USART1_TX", "GPIO"]),
        new("PB7", 137, ["DCMI_VSYNC", "DFSDM1_CKIN5", "FMC_NL", "I2C1_SDA", "I2C4_SDA", "LPUART1_RX", "PSSI_RDY", "PWR_PVD_IN", "TIM17_CH1N", "TIM4_CH2", "USART1_RX", "GPIO"]),
        new("PB8", 139, ["DCMI_D6", "DFSDM1_CKIN7", "ETH_TXD3", "FDCAN1_RX", "I2C1_SCL", "I2C4_SCL", "LTDC_B6", "PSSI_D6", "SDMMC1_CKIN", "SDMMC1_D4", "SDMMC2_D4", "TIM16_CH1", "TIM4_CH3", "UART4_RX", "GPIO"]),
        new("PB9", 140, ["DAC1_EXTI9", "DCMI_D7", "DFSDM1_DATIN7", "FDCAN1_TX", "I2C1_SDA", "I2C4_SDA", "I2C4_SMBA", "I2S2_WS", "LTDC_B7", "PSSI_D7", "SDMMC1_CDIR", "SDMMC1_D5", "SDMMC2_D5", "SPI2_NSS", "TIM17_CH1", "TIM4_CH4", "UART4_TX", "GPIO"]),
        new("PE0", 141, ["DCMI_D2", "FMC_NBL0", "LPTIM1_ETR", "LPTIM2_ETR", "LTDC_R0", "PSSI_D2", "SAI4_MCLK_A", "TIM4_ETR", "UART8_RX", "GPIO"]),
        new("PE1", 142, ["DCMI_D3", "FMC_NBL1", "LPTIM1_IN2", "LTDC_R6", "PSSI_D3", "UART8_TX", "GPIO"]),
    ]);
    public static ST.STM32.STM32H7.ChipPin PE2 { get; } = Chip.GeneratedPin("PE2");
    public static ST.STM32.STM32H7.ChipPin PE3 { get; } = Chip.GeneratedPin("PE3");
    public static ST.STM32.STM32H7.ChipPin PE4 { get; } = Chip.GeneratedPin("PE4");
    public static ST.STM32.STM32H7.ChipPin PE5 { get; } = Chip.GeneratedPin("PE5");
    public static ST.STM32.STM32H7.ChipPin PE6 { get; } = Chip.GeneratedPin("PE6");
    public static ST.STM32.STM32H7.ChipPin PC13 { get; } = Chip.GeneratedPin("PC13");
    public static ST.STM32.STM32H7.ChipPin PC14_OSC32_IN { get; } = Chip.GeneratedPin("PC14-OSC32_IN");
    public static ST.STM32.STM32H7.ChipPin PC15_OSC32_OUT { get; } = Chip.GeneratedPin("PC15-OSC32_OUT");
    public static ST.STM32.STM32H7.ChipPin PF0 { get; } = Chip.GeneratedPin("PF0");
    public static ST.STM32.STM32H7.ChipPin PF1 { get; } = Chip.GeneratedPin("PF1");
    public static ST.STM32.STM32H7.ChipPin PF2 { get; } = Chip.GeneratedPin("PF2");
    public static ST.STM32.STM32H7.ChipPin PF3 { get; } = Chip.GeneratedPin("PF3");
    public static ST.STM32.STM32H7.ChipPin PF4 { get; } = Chip.GeneratedPin("PF4");
    public static ST.STM32.STM32H7.ChipPin PF5 { get; } = Chip.GeneratedPin("PF5");
    public static ST.STM32.STM32H7.ChipPin PF6 { get; } = Chip.GeneratedPin("PF6");
    public static ST.STM32.STM32H7.ChipPin PF7 { get; } = Chip.GeneratedPin("PF7");
    public static ST.STM32.STM32H7.ChipPin PF8 { get; } = Chip.GeneratedPin("PF8");
    public static ST.STM32.STM32H7.ChipPin PF9 { get; } = Chip.GeneratedPin("PF9");
    public static ST.STM32.STM32H7.ChipPin PF10 { get; } = Chip.GeneratedPin("PF10");
    public static ST.STM32.STM32H7.ChipPin PH0_OSC_IN { get; } = Chip.GeneratedPin("PH0-OSC_IN");
    public static ST.STM32.STM32H7.ChipPin PH1_OSC_OUT { get; } = Chip.GeneratedPin("PH1-OSC_OUT");
    public static ST.STM32.STM32H7.ChipPin PC0 { get; } = Chip.GeneratedPin("PC0");
    public static ST.STM32.STM32H7.ChipPin PC1 { get; } = Chip.GeneratedPin("PC1");
    public static ST.STM32.STM32H7.ChipPin PC2_C { get; } = Chip.GeneratedPin("PC2_C");
    public static ST.STM32.STM32H7.ChipPin PC3_C { get; } = Chip.GeneratedPin("PC3_C");
    public static ST.STM32.STM32H7.ChipPin PA0 { get; } = Chip.GeneratedPin("PA0");
    public static ST.STM32.STM32H7.ChipPin PA1 { get; } = Chip.GeneratedPin("PA1");
    public static ST.STM32.STM32H7.ChipPin PA2 { get; } = Chip.GeneratedPin("PA2");
    public static ST.STM32.STM32H7.ChipPin PA3 { get; } = Chip.GeneratedPin("PA3");
    public static ST.STM32.STM32H7.ChipPin PA4 { get; } = Chip.GeneratedPin("PA4");
    public static ST.STM32.STM32H7.ChipPin PA5 { get; } = Chip.GeneratedPin("PA5");
    public static ST.STM32.STM32H7.ChipPin PA6 { get; } = Chip.GeneratedPin("PA6");
    public static ST.STM32.STM32H7.ChipPin PA7 { get; } = Chip.GeneratedPin("PA7");
    public static ST.STM32.STM32H7.ChipPin PC4 { get; } = Chip.GeneratedPin("PC4");
    public static ST.STM32.STM32H7.ChipPin PC5 { get; } = Chip.GeneratedPin("PC5");
    public static ST.STM32.STM32H7.ChipPin PB0 { get; } = Chip.GeneratedPin("PB0");
    public static ST.STM32.STM32H7.ChipPin PB1 { get; } = Chip.GeneratedPin("PB1");
    public static ST.STM32.STM32H7.ChipPin PB2 { get; } = Chip.GeneratedPin("PB2");
    public static ST.STM32.STM32H7.ChipPin PF11 { get; } = Chip.GeneratedPin("PF11");
    public static ST.STM32.STM32H7.ChipPin PF12 { get; } = Chip.GeneratedPin("PF12");
    public static ST.STM32.STM32H7.ChipPin PF13 { get; } = Chip.GeneratedPin("PF13");
    public static ST.STM32.STM32H7.ChipPin PF14 { get; } = Chip.GeneratedPin("PF14");
    public static ST.STM32.STM32H7.ChipPin PF15 { get; } = Chip.GeneratedPin("PF15");
    public static ST.STM32.STM32H7.ChipPin PG0 { get; } = Chip.GeneratedPin("PG0");
    public static ST.STM32.STM32H7.ChipPin PG1 { get; } = Chip.GeneratedPin("PG1");
    public static ST.STM32.STM32H7.ChipPin PE7 { get; } = Chip.GeneratedPin("PE7");
    public static ST.STM32.STM32H7.ChipPin PE8 { get; } = Chip.GeneratedPin("PE8");
    public static ST.STM32.STM32H7.ChipPin PE9 { get; } = Chip.GeneratedPin("PE9");
    public static ST.STM32.STM32H7.ChipPin PE10 { get; } = Chip.GeneratedPin("PE10");
    public static ST.STM32.STM32H7.ChipPin PE11 { get; } = Chip.GeneratedPin("PE11");
    public static ST.STM32.STM32H7.ChipPin PE12 { get; } = Chip.GeneratedPin("PE12");
    public static ST.STM32.STM32H7.ChipPin PE13 { get; } = Chip.GeneratedPin("PE13");
    public static ST.STM32.STM32H7.ChipPin PE14 { get; } = Chip.GeneratedPin("PE14");
    public static ST.STM32.STM32H7.ChipPin PE15 { get; } = Chip.GeneratedPin("PE15");
    public static ST.STM32.STM32H7.ChipPin PB10 { get; } = Chip.GeneratedPin("PB10");
    public static ST.STM32.STM32H7.ChipPin PB11 { get; } = Chip.GeneratedPin("PB11");
    public static ST.STM32.STM32H7.ChipPin PB12 { get; } = Chip.GeneratedPin("PB12");
    public static ST.STM32.STM32H7.ChipPin PB13 { get; } = Chip.GeneratedPin("PB13");
    public static ST.STM32.STM32H7.ChipPin PB14 { get; } = Chip.GeneratedPin("PB14");
    public static ST.STM32.STM32H7.ChipPin PB15 { get; } = Chip.GeneratedPin("PB15");
    public static ST.STM32.STM32H7.ChipPin PD8 { get; } = Chip.GeneratedPin("PD8");
    public static ST.STM32.STM32H7.ChipPin PD9 { get; } = Chip.GeneratedPin("PD9");
    public static ST.STM32.STM32H7.ChipPin PD10 { get; } = Chip.GeneratedPin("PD10");
    public static ST.STM32.STM32H7.ChipPin PD11 { get; } = Chip.GeneratedPin("PD11");
    public static ST.STM32.STM32H7.ChipPin PD12 { get; } = Chip.GeneratedPin("PD12");
    public static ST.STM32.STM32H7.ChipPin PD13 { get; } = Chip.GeneratedPin("PD13");
    public static ST.STM32.STM32H7.ChipPin PD14 { get; } = Chip.GeneratedPin("PD14");
    public static ST.STM32.STM32H7.ChipPin PD15 { get; } = Chip.GeneratedPin("PD15");
    public static ST.STM32.STM32H7.ChipPin PG2 { get; } = Chip.GeneratedPin("PG2");
    public static ST.STM32.STM32H7.ChipPin PG3 { get; } = Chip.GeneratedPin("PG3");
    public static ST.STM32.STM32H7.ChipPin PG4 { get; } = Chip.GeneratedPin("PG4");
    public static ST.STM32.STM32H7.ChipPin PG5 { get; } = Chip.GeneratedPin("PG5");
    public static ST.STM32.STM32H7.ChipPin PG6 { get; } = Chip.GeneratedPin("PG6");
    public static ST.STM32.STM32H7.ChipPin PG7 { get; } = Chip.GeneratedPin("PG7");
    public static ST.STM32.STM32H7.ChipPin PG8 { get; } = Chip.GeneratedPin("PG8");
    public static ST.STM32.STM32H7.ChipPin PC6 { get; } = Chip.GeneratedPin("PC6");
    public static ST.STM32.STM32H7.ChipPin PC7 { get; } = Chip.GeneratedPin("PC7");
    public static ST.STM32.STM32H7.ChipPin PC8 { get; } = Chip.GeneratedPin("PC8");
    public static ST.STM32.STM32H7.ChipPin PC9 { get; } = Chip.GeneratedPin("PC9");
    public static ST.STM32.STM32H7.ChipPin PA8 { get; } = Chip.GeneratedPin("PA8");
    public static ST.STM32.STM32H7.ChipPin PA9 { get; } = Chip.GeneratedPin("PA9");
    public static ST.STM32.STM32H7.ChipPin PA10 { get; } = Chip.GeneratedPin("PA10");
    public static ST.STM32.STM32H7.ChipPin PA11 { get; } = Chip.GeneratedPin("PA11");
    public static ST.STM32.STM32H7.ChipPin PA12 { get; } = Chip.GeneratedPin("PA12");
    public static ST.STM32.STM32H7.ChipPin PA13_JTMS_SWDIO_ { get; } = Chip.GeneratedPin("PA13(JTMS/SWDIO)");
    public static ST.STM32.STM32H7.ChipPin PA14_JTCK_SWCLK_ { get; } = Chip.GeneratedPin("PA14(JTCK/SWCLK)");
    public static ST.STM32.STM32H7.ChipPin PA15_JTDI_ { get; } = Chip.GeneratedPin("PA15(JTDI)");
    public static ST.STM32.STM32H7.ChipPin PC10 { get; } = Chip.GeneratedPin("PC10");
    public static ST.STM32.STM32H7.ChipPin PC11 { get; } = Chip.GeneratedPin("PC11");
    public static ST.STM32.STM32H7.ChipPin PC12 { get; } = Chip.GeneratedPin("PC12");
    public static ST.STM32.STM32H7.ChipPin PD0 { get; } = Chip.GeneratedPin("PD0");
    public static ST.STM32.STM32H7.ChipPin PD1 { get; } = Chip.GeneratedPin("PD1");
    public static ST.STM32.STM32H7.ChipPin PD2 { get; } = Chip.GeneratedPin("PD2");
    public static ST.STM32.STM32H7.ChipPin PD3 { get; } = Chip.GeneratedPin("PD3");
    public static ST.STM32.STM32H7.ChipPin PD4 { get; } = Chip.GeneratedPin("PD4");
    public static ST.STM32.STM32H7.ChipPin PD5 { get; } = Chip.GeneratedPin("PD5");
    public static ST.STM32.STM32H7.ChipPin PD6 { get; } = Chip.GeneratedPin("PD6");
    public static ST.STM32.STM32H7.ChipPin PD7 { get; } = Chip.GeneratedPin("PD7");
    public static ST.STM32.STM32H7.ChipPin PG9 { get; } = Chip.GeneratedPin("PG9");
    public static ST.STM32.STM32H7.ChipPin PG10 { get; } = Chip.GeneratedPin("PG10");
    public static ST.STM32.STM32H7.ChipPin PG11 { get; } = Chip.GeneratedPin("PG11");
    public static ST.STM32.STM32H7.ChipPin PG12 { get; } = Chip.GeneratedPin("PG12");
    public static ST.STM32.STM32H7.ChipPin PG13 { get; } = Chip.GeneratedPin("PG13");
    public static ST.STM32.STM32H7.ChipPin PG14 { get; } = Chip.GeneratedPin("PG14");
    public static ST.STM32.STM32H7.ChipPin PG15 { get; } = Chip.GeneratedPin("PG15");
    public static ST.STM32.STM32H7.ChipPin PB3_JTDO_TRACESWO_ { get; } = Chip.GeneratedPin("PB3(JTDO/TRACESWO)");
    public static ST.STM32.STM32H7.ChipPin PB4_NJTRST_ { get; } = Chip.GeneratedPin("PB4(NJTRST)");
    public static ST.STM32.STM32H7.ChipPin PB5 { get; } = Chip.GeneratedPin("PB5");
    public static ST.STM32.STM32H7.ChipPin PB6 { get; } = Chip.GeneratedPin("PB6");
    public static ST.STM32.STM32H7.ChipPin PB7 { get; } = Chip.GeneratedPin("PB7");
    public static ST.STM32.STM32H7.ChipPin PB8 { get; } = Chip.GeneratedPin("PB8");
    public static ST.STM32.STM32H7.ChipPin PB9 { get; } = Chip.GeneratedPin("PB9");
    public static ST.STM32.STM32H7.ChipPin PE0 { get; } = Chip.GeneratedPin("PE0");
    public static ST.STM32.STM32H7.ChipPin PE1 { get; } = Chip.GeneratedPin("PE1");
}
