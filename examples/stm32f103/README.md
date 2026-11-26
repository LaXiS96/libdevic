## Setup

- Obtain latest official `arm-none-eabi` toolchain: https://gitlab.arm.com/tooling/gnu-toolchains-for-arm
  - Update path in `cmake/toolchain-arm-none-eabi.cmake` and set VSCode setting `cortex-debug.armToolchainPath`
- Install `openocd` and `gdb`

TODO add tasks for flashing and configuration for debugging
`openocd -f examples/stm32f103/openocd.cfg -c "program build/examples/stm32f103/examples_stm32f103.elf verify reset exit"`
