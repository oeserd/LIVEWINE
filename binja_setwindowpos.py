#!/usr/bin/env python3

import argparse
from pathlib import Path

from binaryninja import load


def progress(current, total):
    if not total:
        return True
    percent = current * 100 // total
    if percent % 10 == 0:
        print(f"load/analysis: {percent}%", flush=True)
    return True


def dump_il(function, ref_address, name, il):
    instructions = [instruction for block in il for instruction in block]
    if not instructions:
        return

    nearest = min(range(len(instructions)), key=lambda i: abs(instructions[i].address - ref_address))
    start = max(0, nearest - 12)
    end = min(len(instructions), nearest + 13)
    print(f"  {name}:")
    for index in range(start, end):
        instruction = instructions[index]
        marker = ">" if index == nearest else " "
        print(f"  {marker} {instruction.address:#x}: {instruction}")


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("binary", type=Path)
    parser.add_argument("database", type=Path)
    args = parser.parse_args()

    options = {
        "analysis.mode": "basic",
        "analysis.linearSweep.autorun": True,
    }
    view = load(str(args.binary), options=options, progress_func=progress)
    if view is None:
        raise SystemExit(f"failed to load {args.binary}")

    symbols = [symbol for symbol in view.get_symbols() if "SetWindowPos" in symbol.name]
    print("SetWindowPos symbols:")
    for symbol in symbols:
        print(f"  {symbol.address:#x} {symbol.type.name} {symbol.name}")

    seen = set()
    for symbol in symbols:
        for ref in view.get_code_refs(symbol.address):
            key = (ref.function.start, ref.address)
            if key in seen:
                continue
            seen.add(key)
            function = ref.function
            print(f"\nreference {ref.address:#x} in {function.start:#x} {function.name}")
            dump_il(function, ref.address, "MLIL", function.mlil)
            dump_il(function, ref.address, "HLIL", function.hlil)

    print(f"\nreferences found: {len(seen)}")
    print(f"writing database: {args.database}", flush=True)
    if not view.create_database(str(args.database), progress_func=progress):
        raise SystemExit("failed to create Binary Ninja database")
    view.file.close()


if __name__ == "__main__":
    main()
