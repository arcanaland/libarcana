# SPDX-FileCopyrightText: 2026 Adam Fidel
# SPDX-License-Identifier: MIT

import '../just/common.just'

# Recipe bodies and the podman shim's paths are all written from the repo root
set working-directory := '..'

fuzz_dir := build_root / "fuzz"
coverage_dir := build_root / "fuzz-coverage"

# Neither is committed
corpus := fuzz_dir / "corpus"
crashes := fuzz_dir / "crashes"

inputs := "fuzz/inputs"

default:
    @just --list fuzz

# Configure a libFuzzer build with Clang.
[script]
configure-fuzz dir=fuzz_dir sanitize=("fuzzer-no-link," + sanitizers) flags="": configure
    cmake -S . -B {{dir}} -G Ninja \
        -DCMAKE_TOOLCHAIN_FILE="$PWD/{{build_dir}}/generators/conan_toolchain.cmake" \
        -DCMAKE_CXX_COMPILER=clang++ \
        -DCMAKE_CXX_FLAGS="{{flags}}" \
        -DCMAKE_BUILD_TYPE={{build_type}} \
        -DARCANA_FUZZ=ON \
        -DARCANA_SANITIZE={{sanitize}} \
        -DARCANA_BUILD_TESTS=OFF \
        -DARCANA_BUILD_BENCH=OFF \
        -DARCANA_INSTALL=OFF

# Build every fuzzer.
[group('fuzz')]
[script]
build: configure-fuzz
    cmake --build {{fuzz_dir}}

# e.g. `just fuzz run deck 600`
[doc('Fuzz one target, growing its corpus. Extra arguments go to libFuzzer.')]
[group('fuzz')]
[script]
run target seconds="60" *args: build
    export UBSAN_OPTIONS=print_stacktrace=1
    mkdir -p {{corpus}}/{{target}} {{crashes}}/{{target}}

    dict=()
    case {{target}} in
        deck|surrogate) dict=(-dict=fuzz/dict/toml.dict) ;;
    esac

    # libFuzzer writes what it finds to the first directory
    {{fuzz_dir}}/fuzz/fuzz_{{target}} \
        -max_total_time={{seconds}} \
        -timeout=10 \
        -print_final_stats=1 \
        -artifact_prefix={{crashes}}/{{target}}/ \
        "${dict[@]}" {{args}} \
        {{corpus}}/{{target}} $(ls -d {{inputs}}/{{target}}/*/)

[doc('Run one input through a fuzzer, without mutating it.')]
[group('fuzz')]
[script]
replay target file: build
    UBSAN_OPTIONS=print_stacktrace=1 \
    {{fuzz_dir}}/fuzz/fuzz_{{target}} {{quote(file)}}

[doc('Shrink a crashing input, and name the result for regressions/.')]
[group('fuzz')]
[script]
minimize target file seconds="60": build
    mkdir -p {{crashes}}/{{target}}
    smallest=$(mktemp)
    cp {{quote(file)}} "$smallest"

    {{fuzz_dir}}/fuzz/fuzz_{{target}} \
        -minimize_crash=1 \
        -max_total_time={{seconds}} \
        -exact_artifact_path="$smallest" \
        {{quote(file)}}

    kept={{crashes}}/{{target}}/crash-$(sha1sum "$smallest" | cut -d' ' -f1)
    cp "$smallest" "$kept"
    echo "$(stat -c %s {{quote(file)}}) -> $(stat -c %s "$kept") bytes: $kept"
    echo "Once it is fixed, copy it to {{inputs}}/{{target}}/regressions/"

[doc('Prune a corpus to the fewest inputs with the same coverage.')]
[group('fuzz')]
[script]
merge target: build
    pruned={{corpus}}/{{target}}.pruned
    rm -rf "$pruned"
    mkdir -p "$pruned" {{corpus}}/{{target}}

    {{fuzz_dir}}/fuzz/fuzz_{{target}} -merge=1 \
        "$pruned" $(ls -d {{inputs}}/{{target}}/*/) {{corpus}}/{{target}}

    before=$(ls {{corpus}}/{{target}} | wc -l)
    rm -rf {{corpus}}/{{target}}
    mv "$pruned" {{corpus}}/{{target}}
    echo "{{target}}: $before -> $(ls {{corpus}}/{{target}} | wc -l) files, $(du -sb {{corpus}}/{{target}} | cut -f1) bytes"

[doc('Report which lines the inputs and the corpus reach.')]
[group('fuzz')]
[script]
coverage target: (configure-fuzz coverage_dir "fuzzer-no-link" "-fprofile-instr-generate -fcoverage-mapping")
    cmake --build {{coverage_dir}} --target fuzz_{{target}}

    bin={{coverage_dir}}/fuzz/fuzz_{{target}}
    out={{coverage_dir}}/report/{{target}}
    rm -rf "$out"
    mkdir -p "$out" {{corpus}}/{{target}}

    LLVM_PROFILE_FILE="$out/raw.profraw" "$bin" -runs=0 \
        {{corpus}}/{{target}} $(ls -d {{inputs}}/{{target}}/*/)
    llvm-profdata merge -sparse "$out/raw.profraw" -o "$out/merged.profdata"

    llvm-cov show "$bin" -instr-profile="$out/merged.profdata" \
        -format=html -show-branches=count -output-dir="$out" src include
    llvm-cov report "$bin" -instr-profile="$out/merged.profdata" src include
    echo "wrote $out/index.html"
