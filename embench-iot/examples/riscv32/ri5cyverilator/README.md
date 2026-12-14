# Configuration

## Building

```sh
scons --config-dir=examples/riscv32/ri5cyverilator/ user_libs=-lm cc=riscv32-unknown-none-elf-gcc
```
NUM_CPU=$(nproc) scons --config-dir=examples/riscv32/ri5cyverilator/ \
  cc=riscv32-unknown-elf-gcc \
  ld=riscv32-unknown-elf-gcc \
  cflags="-Os -fdata-sections -ffunction-sections -march=rv32imc_zfinx_xcorev -mabi=ilp32" \
  ldflags="-Wl,-gc-sections -specs=nosys.specs -march=rv32imc_zfinx_xcorev -mabi=ilp32" \
  user_libs=-lm

  file bd/src/nettle-aes/nettle-aes
./benchmark_size.py