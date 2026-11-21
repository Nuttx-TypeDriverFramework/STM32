# STM32H723 host definitions

The ST package supplies the named STM32H723ZGT6 and STM32H723VGT6 parts,
their package-specific pins, peripheral identities and HAL field definitions.
The ICS UART firmware takes its selection from the
[board device tree](../../../../../boards/ics/ics-stm32h723zg/host/board.cs).

To regenerate the ST host definitions, run these commands from the customer
repository root.

    python modules/soc/st/stm32/h7/host/tools/import_pins.py
    dotnet run --project modules/soc/st/stm32/h7/host/tools/Stm32H7Codegen.csproj -- generate --compiler arm-none-eabi-gcc

The ST pin XML snapshots are from STM32_open_pin_data commit
7d1f1514ed5583ec5007ad91236b4e1d377295b1. The import script checks their
SHA-256, physical position coverage, package identity and GPIO count before
writing h723.host-shape.def. The copied source/LICENSE.txt carries the license.
