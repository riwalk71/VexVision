# VexVision
#
# This is free software licensed under the GNU LGPL v2.1.
# You may redistribute and/or modify it under the terms of that license.
#
# See the LICENSE file in the project root for details.
#

import argparse
import json
from pathlib import Path


ACTIVATION_MAP = {
    "relu": "ActivationType::RELU",
    "softmax": "ActivationType::SOFTMAX",
    "linear": "ActivationType::LINEAR",
}


def format_float_list(values, per_line=8):
    out = []
    for i in range(0, len(values), per_line):
        chunk = values[i:i + per_line]
        out.append("    " + ", ".join(f"{float(v):.9g}f" if "e" in f"{float(v):.9g}" else f"{float(v):.9f}f" for v in chunk))
    return ",\n".join(out)


def flatten_input_major(weights):
    rows = len(weights)
    cols = len(weights[0])
    flat = []
    for r in range(rows):
        for c in range(cols):
            flat.append(weights[r][c])
    return flat, rows, cols


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("input_json", type=Path)
    parser.add_argument("--symbol-prefix", required=True, help="e.g. horizontal or proximity")
    parser.add_argument("--header-path", type=Path, required=True)
    parser.add_argument("--cpp-out", type=Path, required=True)
    parser.add_argument("--network-symbol", required=True, help="e.g. HORIZONTAL_NETWORK_DEF")
    args = parser.parse_args()

    model = json.loads(args.input_json.read_text())
    layers = model["layers"]
    prefix = args.symbol_prefix.upper()

    cpp_lines = []
    cpp_lines.append(f'#include "{args.header_path.name}"')
    cpp_lines.append("")
    cpp_lines.append("namespace {")

    layer_defs = []

    for idx, layer in enumerate(layers):
        weights_2d = layer["weights"]
        biases = layer["biases"]
        flat_weights, input_size, output_size = flatten_input_major(weights_2d)
        activation = ACTIVATION_MAP[layer["activation"]]

        w_name = f"{prefix}_L{idx}_WEIGHTS"
        b_name = f"{prefix}_L{idx}_BIASES"

        cpp_lines.append(f"const float {w_name}[] = {{")
        cpp_lines.append(format_float_list(flat_weights))
        cpp_lines.append("};")
        cpp_lines.append("")

        cpp_lines.append(f"const float {b_name}[] = {{")
        cpp_lines.append(format_float_list(biases))
        cpp_lines.append("};")
        cpp_lines.append("")

        layer_defs.append((input_size, output_size, w_name, b_name, activation))

    cpp_lines.append(f"const DenseLayerDef {prefix}_LAYERS[] = {{")
    for i, (inp, out, w_name, b_name, act) in enumerate(layer_defs):
        comma = "," if i < len(layer_defs) - 1 else ""
        cpp_lines.append(
            f"    {{{inp}, {out}, {w_name}, {b_name}, {act}}}{comma}"
        )
    cpp_lines.append("};")
    cpp_lines.append("")
    cpp_lines.append("} // namespace")
    cpp_lines.append("")

    final_output_size = layer_defs[-1][1]
    input_size = layer_defs[0][0]
    cpp_lines.append(
        f'const DenseNetworkDef {args.network_symbol} = '
        f'{{{input_size}, {final_output_size}, {len(layer_defs)}, {prefix}_LAYERS}};'
    )
    cpp_lines.append("")

    args.cpp_out.write_text("\n".join(cpp_lines))

    print(f"Wrote {args.cpp_out}")


if __name__ == "__main__":
    main()