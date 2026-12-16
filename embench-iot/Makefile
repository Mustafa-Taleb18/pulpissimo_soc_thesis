# ==============================================================================
# Portable Pulpissimo + Embench-IoT Build & RTL Simulation Makefile
# ==============================================================================

# --- User-Configurable Parameters (no inline comments so Make keeps values exact) ---
# EXT     : xcorev | nohwloop | base
EXT       ?= xcorev
# BENCH   : all | exact src/ name (nettle-aes) | substring (aes) | list (aes,crc32)
BENCH     ?= all
# UART    : 1 = print CYCLES over UART | 0 = silent execution
UART      ?= 1
# UART_HW : 0 = fast RTL stdout (CONFIG_IO_UART=0) | 1 = APB UART peripheral
UART_HW   ?= 0
# UART_CONT : 0 = no background UART uDMA | 1 = concurrent UART uDMA RX/TX
UART_CONT ?= 0
CONT_BYTES ?= 8192
export CONT_BYTES
# MODE    : fast = 1 iteration (WARMUP=0) | full = standard Embench GSF=1
MODE      ?= fast
# OPT     : -O2 | -O3 | -Os
OPT       ?= -O2
# CPU_MHZ : Pulpissimo FC clock frequency in MHz
CPU_MHZ   ?= 50
# TIMEOUT : QuestaSim timeout per benchmark (seconds)
TIMEOUT   ?= 1800

EXT_CLEAN     := $(strip $(EXT))
BENCH_CLEAN   := $(strip $(BENCH))
UART_CLEAN    := $(strip $(UART))
UART_HW_CLEAN := $(strip $(UART_HW))
UART_CONT_CLEAN := $(strip $(UART_CONT))
MODE_CLEAN    := $(strip $(MODE))
OPT_CLEAN     := $(strip $(OPT))
OPT_TAG       := $(subst -,,$(OPT_CLEAN))

# --- Portable Toolchain & SoC Path Auto-Detection ---
ROOT_DIR      := $(abspath ..)
PULPRT_HOME   ?= $(ROOT_DIR)/sw/pulp-runtime
VSIM_PATH     ?= $(ROOT_DIR)/build/questasim
CONFIG_DIR    := examples/riscv32/pulpissimo
RESULTS_DIR   := results

DEFAULT_GCC_BIN    := /import/lab/users/taleb/tools/pulp-gcc-xcorev/bin
DEFAULT_QUESTA_BIN := /import/public/Linux/modelsim_10.7c/modeltech/bin

GCC_BIN := $(if $(PULP_RISCV_GCC_TOOLCHAIN),$(PULP_RISCV_GCC_TOOLCHAIN)/bin,$(dir $(shell command -v riscv32-unknown-elf-gcc 2>/dev/null)))
ifeq ($(strip $(GCC_BIN)),)
  ifneq ($(wildcard $(DEFAULT_GCC_BIN)/riscv32-unknown-elf-gcc),)
    GCC_BIN := $(DEFAULT_GCC_BIN)
  endif
endif

VSIM_BIN := $(dir $(shell command -v vsim 2>/dev/null))
ifeq ($(strip $(VSIM_BIN)),)
  ifneq ($(wildcard $(DEFAULT_QUESTA_BIN)/vsim),)
    VSIM_BIN := $(DEFAULT_QUESTA_BIN)
  endif
endif

export PATH := $(GCC_BIN):$(VSIM_BIN):$(PATH)
export PULPRT_HOME
export VSIM_PATH

# --- ISA Extension Selection ---
ifeq ($(EXT_CLEAN),xcorev)
  MARCH := rv32imc_zfinx_xcorev
  EXTRA_ARCH_FLAGS :=
else ifeq ($(EXT_CLEAN),nohwloop)
  MARCH := rv32imc_zfinx_xcorev
  EXTRA_ARCH_FLAGS := -mno-pulp-hwloop
else ifeq ($(EXT_CLEAN),base)
  MARCH := rv32imc_zfinx
  EXTRA_ARCH_FLAGS :=
else
  $(error Unknown EXT='$(EXT_CLEAN)'. Use EXT=xcorev, EXT=nohwloop, or EXT=base)
endif

# --- Iteration Mode & UART Flags ---
ifeq ($(MODE_CLEAN),fast)
  WARMUP_FLAG := -DWARMUP_HEAT=0
else
  WARMUP_FLAG :=
endif

ifeq ($(UART_CLEAN),1)
  NO_UART_FLAG :=
else
  NO_UART_FLAG := --no-uart
endif

BUILD_DIR := bd-$(EXT_CLEAN)-$(OPT_TAG)-$(MODE_CLEAN)-uart$(UART_CLEAN)-hw$(UART_HW_CLEAN)-cont$(UART_CONT_CLEAN)
RT_DIR    := $(CONFIG_DIR)/rt_objs
CRT0_OBJ  := $(RT_DIR)/crt0.o
RT_LIB    := $(CONFIG_DIR)/libpulp_rt.a

PULP_INC_DEFS := \
  -D__cv32e40p__ -U__riscv__ -UARCHI_CORE_HAS_PULPV2 \
  -fno-jump-tables -fno-tree-loop-distribute-patterns \
  -D__PLATFORM__=ARCHI_PLATFORM_RTL \
  -DCONFIG_IO_UART=$(UART_HW_CLEAN) -DCONFIG_IO_UART_BAUDRATE=115200 -DCONFIG_IO_UART_ITF=0 \
  -include chips/pulpissimo/config.h \
  -I$(PULPRT_HOME)/include/chips/pulpissimo \
  -I$(PULPRT_HOME)/drivers/gpio/include \
  -I$(PULPRT_HOME)/drivers/pulpissimo/rtl_sim/io_mux/include \
  -I$(PULPRT_HOME)/lib/libc/minimal/include \
  -I$(PULPRT_HOME)/include \
  -I$(PULPRT_HOME)/kernel

CFLAGS := $(OPT_CLEAN) -ffunction-sections -fdata-sections \
  -march=$(MARCH) -mabi=ilp32 $(EXTRA_ARCH_FLAGS) \
  -DUART_ENABLE=$(UART_CLEAN) -DUART_CONT=$(UART_CONT_CLEAN) -DCONT_BYTES=$(CONT_BYTES) $(WARMUP_FLAG) $(PULP_INC_DEFS)

LDFLAGS := -march=rv32imc_zfinx_xcorev -mabi=ilp32 -nostartfiles -nostdlib \
  -Wl,--gc-sections -L$(PULPRT_HOME)/kernel -Tchips/pulpissimo/link.ld \
  $(CRT0_OBJ) $(RT_LIB)

RT_C_SRCS := \
  $(PULPRT_HOME)/kernel/fll-v1.c \
  $(PULPRT_HOME)/kernel/freq-domains.c \
  $(PULPRT_HOME)/kernel/chips/pulpissimo/soc.c \
  $(PULPRT_HOME)/drivers/gpio/gpio.c \
  $(PULPRT_HOME)/drivers/pulpissimo/rtl_sim/io_mux/src/io_mux.c \
  $(PULPRT_HOME)/lib/libc/minimal/io.c \
  $(PULPRT_HOME)/lib/libc/minimal/fprintf.c \
  $(PULPRT_HOME)/lib/libc/minimal/prf.c \
  $(PULPRT_HOME)/lib/libc/minimal/sprintf.c \
  $(PULPRT_HOME)/kernel/init.c \
  $(PULPRT_HOME)/kernel/kernel.c \
  $(PULPRT_HOME)/kernel/alloc.c \
  $(PULPRT_HOME)/kernel/alloc_pool.c \
  $(PULPRT_HOME)/kernel/irq.c \
  $(PULPRT_HOME)/kernel/soc_event.c \
  $(PULPRT_HOME)/kernel/bench.c \
  $(PULPRT_HOME)/drivers/uart.c

RT_S_SRCS := \
  $(PULPRT_HOME)/kernel/crt0.S \
  $(PULPRT_HOME)/kernel/irq_asm.S

# --- Embedded Python Helpers ---
define RESOLVE_BENCH_PY
import os, re, sys
from pathlib import Path

all_benches = sorted(p.name for p in Path("src").iterdir() if p.is_dir())
spec = sys.argv[1].strip()
if spec == "all":
    print(" ".join(all_benches))
    sys.exit(0)

tokens = [t for t in re.split(r"[\s,]+", spec) if t]
resolved = []
for tok in tokens:
    if tok in all_benches:
        matches = [tok]
    else:
        matches = [b for b in all_benches if tok in b]
    if not matches:
        sys.stderr.write(f"Error: No benchmark in src/ matches '{tok}'.\nAvailable: {', '.join(all_benches)}\n")
        sys.exit(1)
    for m in matches:
        if m not in resolved:
            resolved.append(m)

print(" ".join(resolved))
endef
export RESOLVE_BENCH_PY

define EXPORT_CSV_PY
import csv, datetime, os, re, shutil, subprocess, sys
from pathlib import Path

benches = sys.argv[1].split()
bdir, rdir = Path(sys.argv[2]), Path(sys.argv[3])
ext, march, opt, mode, uart, uart_cont = sys.argv[4:10]
mhz = float(sys.argv[10])

ts_iso = datetime.datetime.now().strftime("%Y-%m-%dT%H:%M:%S")
hdr = [
    "timestamp", "benchmark", "ext", "march", "opt", "mode",
    "uart", "uart_cont", "cont_bytes", "uart_rx_bytes", "aes_iters", "cycles", "time_ms", "instrs", "reg_instrs", "xcorev_instrs",
    "text_bytes", "data_bytes", "bss_bytes", "total_bytes"
]

pulptrace_py = Path("../sw/pulp-runtime/scripts/pulptrace").resolve()
objdump_bin = shutil.which("riscv32-unknown-elf-objdump") or "/import/lab/users/taleb/tools/pulp-gcc-xcorev/bin/riscv32-unknown-elf-objdump"
nm_bin = shutil.which("riscv32-unknown-elf-nm") or "/import/lab/users/taleb/tools/pulp-gcc-xcorev/bin/riscv32-unknown-elf-nm"
trace_out = rdir / "latest_trace.txt"

def get_trigger_addrs(elf_path: Path):
    if not elf_path.exists():
        return None, None
    out = subprocess.check_output([nm_bin, str(elf_path)], text=True)
    addrs = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3 and parts[2] in ("start_trigger", "stop_trigger"):
            addrs[parts[2]] = int(parts[0], 16)
    return addrs.get("start_trigger"), addrs.get("stop_trigger")

def count_trace_instrs(trace_path: Path, elf_path: Path):
    if not trace_path.exists():
        return -1, -1, -1
    start_addr, stop_addr = get_trigger_addrs(elf_path)
    lines = trace_path.read_text(errors="replace").splitlines()

    win_total = win_xcorev = 0
    in_win = False

    # Format: <cycle>  <pc>: [optional <symbol>]  <mnemonic> ...
    line_re = re.compile(r"^\s*\d+\s+([0-9a-fA-F]+):\s+(?:<[^>]+>\s+)?([a-z][a-z0-9_.]*)")

    for line in lines:
        m = line_re.match(line)
        if not m:
            continue
        pc = int(m.group(1), 16)
        op = m.group(2).lower()

        if start_addr is not None and pc == start_addr:
            in_win = True

        if in_win:
            win_total += 1
            if op.startswith(("lp.", "p.", "cv.")):
                win_xcorev += 1
            if stop_addr is not None and pc == stop_addr:
                break

    if win_total > 0:
        return win_total, win_total - win_xcorev, win_xcorev
    return -1, -1, -1

rows = []
for b in benches:
    cycles, time_ms = -1, -1
    instrs = reg_instrs = xcorev_instrs = -1
    sim_dir = bdir / "src" / b / "sim_run"
    tr = sim_dir / "transcript"
    elf = bdir / "src" / b / b

    core_logs = sorted(sim_dir.glob("trace_core_*.log"))
    if core_logs and elf.exists() and pulptrace_py.exists():
        subprocess.run(
            [
                sys.executable, str(pulptrace_py),
                "--objdump", objdump_bin,
                "--cycles",
                "--output", str(trace_out),
                str(core_logs[0]), str(elf),
            ],
            check=False,
        )
        instrs, reg_instrs, xcorev_instrs = count_trace_instrs(trace_out, elf)

    cont_bytes = os.environ.get("CONT_BYTES", "8192") if str(uart_cont) != "0" else "0"
    uart_rx_bytes = 0
    aes_iters = 1
    if mode != "fast":
        for cfile in sorted((Path("src") / b).glob("*.c")):
            m_iter = re.search(r"#define\s+LOCAL_SCALE_FACTOR\s+(\d+)", cfile.read_text(errors="replace"))
            if m_iter:
                aes_iters = int(m_iter.group(1))
                break

    if tr.exists():
        txt = tr.read_text(errors="replace")
        m = re.search(r"CYCLES:\s*(\d+)", txt)
        if m:
            cycles = int(m.group(1))
            time_ms = round(cycles / (mhz * 1000.0), 6)
        m_rx = re.search(r"UART_RX_BYTES:\s*(\d+)", txt)
        if m_rx:
            uart_rx_bytes = int(m_rx.group(1))

    text_b = data_b = bss_b = tot_b = -1
    if elf.exists():
        out = subprocess.check_output(
            ["riscv32-unknown-elf-size", str(elf)], text=True
        ).splitlines()
        if len(out) >= 2:
            parts = out[1].split()
            text_b, data_b, bss_b, tot_b = map(int, parts[:4])

    rows.append([
        ts_iso, b, ext, march, opt, mode, uart, uart_cont, cont_bytes, uart_rx_bytes, aes_iters,
        cycles, time_ms, instrs, reg_instrs, xcorev_instrs,
        text_b, data_b, bss_b, tot_b
    ])

all_csv = rdir / "all_runs.csv"
write_hdr = not all_csv.exists() or all_csv.stat().st_size == 0
with all_csv.open("a", newline="") as f:
    w = csv.writer(f)
    if write_hdr:
        w.writerow(hdr)
    w.writerows(rows)

if trace_out.exists():
    print(f"Updated trace file : {trace_out}")
print(f"Appended master CSV: {all_csv}")
for r in rows:
    print(f"  {r[1]:<15} | EXT={r[2]:<8} | CONT={r[7]} | CB={r[8]:<5} | RX_B={r[9]:<4} | ITERS={r[10]:<3} | CYCLES={r[11]} | INSTRS={r[13]} | XCOREV={r[15]} | TOT={r[19]} B")
endef
export EXPORT_CSV_PY

.PHONY: help runtime build run size list clean distclean

help:
	@echo "Usage:"
	@echo "  make run BENCH=nettle-aes UART=1 EXT=xcorev MODE=fast"
	@echo "  make run BENCH=aes        UART=0 EXT=base   MODE=full"
	@echo "  make run BENCH=all        UART=1 EXT=xcorev MODE=fast"
	@echo "  make list        # Show all valid src/ benchmark names"
	@echo "  make clean       # Remove build directories"
	@echo ""
	@echo "Parameters:"
	@echo "  EXT     : xcorev (default) | nohwloop | base"
	@echo "  BENCH   : all (default) | exact src/ name (nettle-aes) | substring (aes) | list (aes,crc32)"
	@echo "  UART    : 1 (print CYCLES, default) | 0 (silent execution)"
	@echo "  UART_HW : 0 (fast RTL stdout, default) | 1 (APB UART peripheral)"
        @echo "  UART_CONT: 0 (no background UART uDMA, default) | 1 (concurrent UART uDMA RX/TX)"
	@echo "  MODE    : fast (1 iteration, default) | full (standard Embench GSF=1)"
	@echo "  OPT     : -O2 (default) | -O3 | -Os"

list:
	@ls -1 src

runtime: $(RT_LIB)

$(RT_LIB):
	@test -f "$(PULPRT_HOME)/kernel/crt0.S" || { echo "Error: PULPRT_HOME not found at $(PULPRT_HOME)"; exit 1; }
	@mkdir -p $(RT_DIR)
	@for src in $(RT_C_SRCS); do \
		riscv32-unknown-elf-gcc -c "$$src" -o "$(RT_DIR)/$$(basename $${src%.*}).o" \
			-march=rv32imc_zfinx_xcorev -mabi=ilp32 -mno-pulp-hwloop -O3 -g $(PULP_INC_DEFS); \
	done
	@for src in $(RT_S_SRCS); do \
		riscv32-unknown-elf-gcc -c "$$src" -o "$(RT_DIR)/$$(basename $${src%.*}).o" \
			-DLANGUAGE_ASSEMBLY -march=rv32imc_zfinx_xcorev -mabi=ilp32 -mno-pulp-hwloop -O3 -g $(PULP_INC_DEFS); \
	done
	@rm -f $(RT_LIB)
	@riscv32-unknown-elf-ar rcs $(RT_LIB) $$(ls $(RT_DIR)/*.o | grep -v '/crt0\.o$$')

build: $(RT_LIB)
	@set -e; \
	cleanup() { git checkout -- src/ >/dev/null 2>&1 || true; }; \
	trap cleanup EXIT; \
	if [ "$(MODE_CLEAN)" = "fast" ]; then \
		find src -name '*.c' -exec sed -i 's/#define LOCAL_SCALE_FACTOR .*/#define LOCAL_SCALE_FACTOR 1/' {} +; \
	fi; \
	NUM_CPU=$$(nproc) scons \
		--config-dir=$(CONFIG_DIR)/ \
		--build-dir=$(BUILD_DIR) \
		cc=riscv32-unknown-elf-gcc \
		ld=riscv32-unknown-elf-gcc \
		cflags="$(CFLAGS)" \
		ldflags="$(LDFLAGS)" \
		user_libs="m c gcc" \
		gsf=1

run: build
	@set -e; \
	mkdir -p $(RESULTS_DIR); \
	TARGET_BENCHES=$$(python3 -c "$$RESOLVE_BENCH_PY" "$(BENCH_CLEAN)"); \
	echo "Resolved benchmark(s): $$TARGET_BENCHES"; \
	TMP_BD=".bd-run-tmp"; \
	rm -rf "$$TMP_BD"; \
	mkdir -p "$$TMP_BD/src"; \
	for b in $$TARGET_BENCHES; do \
		ln -s "$(abspath $(BUILD_DIR))/src/$$b" "$$TMP_BD/src/$$b"; \
	done; \
	./benchmark_speed.py \
		--builddir "$$TMP_BD" \
		--target-module run_pulpissimo \
		--absolute \
		--timeout $(TIMEOUT) \
		--sim-timeout $(TIMEOUT) \
		--cpu-mhz $(CPU_MHZ) \
		--target-mhz $(CPU_MHZ) \
		$(NO_UART_FLAG) || true; \
	rm -rf "$$TMP_BD"; \
	python3 -c "$$EXPORT_CSV_PY" "$$TARGET_BENCHES" "$(BUILD_DIR)" "$(RESULTS_DIR)" \
		"$(EXT_CLEAN)" "$(MARCH)" "$(OPT_CLEAN)" "$(MODE_CLEAN)" "$(UART_CLEAN)" "$(UART_CONT_CLEAN)" "$(CPU_MHZ)" "$(BENCH_CLEAN)"

size: build
	./benchmark_size.py --builddir $(BUILD_DIR)

clean:
	rm -rf bd-* .bd-run-tmp logs/*

distclean: clean
	rm -rf $(RESULTS_DIR)/*.csv $(RT_DIR) $(RT_LIB)
