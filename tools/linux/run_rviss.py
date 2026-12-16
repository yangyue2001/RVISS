#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 ECOS Team <ecos-all@ict.ac.cn>
#
# SPDX-License-Identifier: MulanPSL-2.0

"""Verify the fixed FW_PAYLOAD on RVISS with real UART input and guest shutdown."""
import argparse
import json
from pathlib import Path
import subprocess
import sys

from run_qemu import sha, verify_boot

ROOT = Path(__file__).resolve().parents[2]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--out', type=Path, default=ROOT / 'build/linux')
    parser.add_argument('--rviss', type=Path, default=ROOT / 'build/extended/rviss')
    parser.add_argument('--boots', type=int, default=3)
    parser.add_argument('--rounds', type=int, default=100)
    parser.add_argument('--timeout', type=int, default=600)
    args = parser.parse_args()
    if args.boots < 1 or not 1 <= args.rounds <= 100000 or args.timeout < 1:
        parser.error('invalid budget')
    out, binary = args.out.resolve(), args.rviss.resolve()
    manifest_file = out / 'artifacts/manifest.json'
    manifest = json.loads(manifest_file.read_text())
    for name, item in manifest['artifacts'].items():
        if sha(out / 'artifacts' / name) != item['sha256']:
            raise RuntimeError(f'artifact identity mismatch: {name}')
    identity = sha(binary)
    # Older manifests were built before the board was snapshotted.
    board = (out / 'artifacts/board.json' if 'board.json' in manifest['artifacts']
             else ROOT / 'src/machine/boards/minimal.json')
    cmd = [str(binary), '-b', '--board', str(board), '--uart-stdin', str(out / 'artifacts/fw_payload.bin')]
    results = []
    (out / 'logs').mkdir(exist_ok=True)
    for i in range(args.boots):
        log = out / 'logs' / f'rviss_{args.rounds}_{i + 1}.log'
        result = verify_boot(cmd, log, args.rounds, args.timeout)
        result['command'] = cmd
        result['guest_shutdown'] = (result['exit_code'] == 0 and
                                    'stop reason: HALTED,' in log.read_text(errors='replace'))
        result['passed'] &= result['guest_shutdown']
        if not result['guest_shutdown']:
            result['error'] = result.get('error', '') + '; missing guest finisher shutdown'
        results.append(result)
        print(json.dumps(result, ensure_ascii=False), flush=True)
        if not result['passed']:
            break
    if identity != sha(binary):
        raise RuntimeError('RVISS binary changed during acceptance')
    report = {'platform': 'RVISS', 'rviss_sha256': identity,
              'manifest_sha256': sha(manifest_file), 'command': cmd,
              'requested_boots': args.boots, 'runs': results,
              'passed': len(results) == args.boots and all(r['passed'] for r in results)}
    path = out / f'acceptance_rviss_{args.rounds}.json'
    path.write_text(json.dumps(report, ensure_ascii=False, indent=2) + '\n')
    print(f'Report: {path}', flush=True)
    return 0 if report['passed'] else 1


if __name__ == '__main__':
    try:
        sys.exit(main())
    except (RuntimeError, OSError, ValueError, subprocess.CalledProcessError) as error:
        print(f'ERROR: {error}', file=sys.stderr)
        sys.exit(1)
