#!/usr/bin/env python3

import argparse
import os
import re
import shutil
import subprocess
from pathlib import Path

from embench_core import log

_cpu_mhz = 50.0
_sim_timeout = 1800
_no_uart = False


def get_target_args(remnant):
    global _cpu_mhz, _sim_timeout, _no_uart
    parser = argparse.ArgumentParser(description='Pulpissimo QuestaSim target args')
    parser.add_argument('--target-mhz', type=float, default=50.0)
    parser.add_argument('--sim-timeout', type=int, default=1800)
    parser.add_argument('--no-uart', action='store_true')
    args = parser.parse_args(remnant)
    _cpu_mhz = args.target_mhz
    _sim_timeout = args.sim_timeout
    _no_uart = args.no_uart
    return args


def decode_results(stdout_str, stderr_str, sim_dir=None):
    if _no_uart:
        if 'Received status core: 0x00000000' not in stdout_str:
            log.debug('Warning: Simulation did not exit cleanly with status 0')
            return None
        if sim_dir is not None:
            (sim_dir / 'cycles.txt').write_text('0\n')
        return 0.001

    match = re.search(r'CYCLES:\s*(\d+)', stdout_str)
    if not match:
        log.debug('Warning: Failed to find CYCLES count in simulation output')
        return None
    cycles = int(match.group(1))
    if sim_dir is not None:
        (sim_dir / 'cycles.txt').write_text(f'{cycles}\n')
    ms_elapsed = cycles / (_cpu_mhz * 1000.0)
    return max(float(ms_elapsed), 0.001)


def run_benchmark(bench, path, args):
    elf_path = Path(path).resolve()
    sim_dir = elf_path.parent / 'sim_run'

    repo_root = Path(__file__).resolve().parents[2]
    pulprt_home = Path(os.environ.get('PULPRT_HOME', repo_root / 'sw/pulp-runtime')).resolve()
    vsim_path = Path(os.environ.get('VSIM_PATH', repo_root / 'build/questasim')).resolve()

    if sim_dir.exists():
        shutil.rmtree(sim_dir)
    (sim_dir / 'stdout').mkdir(parents=True)
    (sim_dir / 'fs').mkdir()
    (sim_dir / 'vectors').mkdir()

    for item in ('modelsim.ini', 'work', 'boot', 'tcl_files', 'waves'):
        src = vsim_path / item
        dst = sim_dir / item
        if src.exists() and not dst.exists():
            dst.symlink_to(src)

    try:
        subprocess.run(
            [
                str(pulprt_home / 'bin/stim_utils.py'),
                f'--binary={elf_path}',
                f'--vectors={sim_dir / "vectors/stim.txt"}',
            ],
            check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE
        )
        subprocess.run(
            [
                str(pulprt_home / 'bin/plp_mkflash'),
                f'--flash-boot-binary={elf_path}',
                f'--stimuli={sim_dir / "vectors/qspi_stim.slm"}',
                '--flash-type=spi',
                '--qpi',
            ],
            check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE
        )
        subprocess.run(
            [
                str(pulprt_home / 'bin/slm_hyper.py'),
                f'--input={sim_dir / "vectors/qspi_stim.slm"}',
                f'--output={sim_dir / "vectors/hyper_stim.slm"}',
            ],
            check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE
        )

        env = os.environ.copy()
        env['VSIM_RUNNER_FLAGS'] = (
            '+ENTRY_POINT=0x1c008080 -permit_unmatched_virtual_intf '
            '-gBAUDRATE=115200 +bootmode=jtag'
        )
        tcl_cfg = vsim_path / 'tcl_files/config/run_and_exit.tcl'
        tcl_run = vsim_path / 'tcl_files/run.tcl'

        res = subprocess.run(
            [
                'vsim', '-64', '-c',
                '-do', f'source {tcl_cfg}',
                '-do', f'source {tcl_run}; run_and_exit;',
            ],
            cwd=str(sim_dir),
            env=env,
            stdout=subprocess.PIPE,
            stderr=subprocess.PIPE,
            timeout=_sim_timeout,
        )
    except subprocess.TimeoutExpired:
        log.warning(f'Warning: QuestaSim run of {bench} timed out after {_sim_timeout}s.')
        return None
    except subprocess.CalledProcessError as err:
        log.warning(f'Warning: Stimulus generation failed for {bench}: {err}')
        return None

    return decode_results(
        res.stdout.decode('utf-8', errors='replace'),
        res.stderr.decode('utf-8', errors='replace'),
        sim_dir=sim_dir,
    )
