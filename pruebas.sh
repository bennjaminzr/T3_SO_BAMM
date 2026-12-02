set -u
export LC_ALL=C

cd "$(dirname "$0")" || exit 1

WORKDIR=$(mktemp -d)
trap 'rm -rf "$WORKDIR"' EXIT

FLAGS="-Wall -Wextra -std=c++17 -g -O1"
MECHANISMS="contigua enlazada indexada"
CONFIGS=(
    "2 4 20 100 7 200"
    "1 4 20 100 3 200"
    "3 1 5 300 11 300"
    "1 8 1 50 5 300"
    "1 4 300 500 2 100"
    "4 4 1 8 9 400"
)

failures=0
runs=0

fail() {
    echo "FALLA: $1"
    failures=$((failures + 1))
}

extract() {
    grep -oE "$1" "$2" | head -1 | grep -oE '[0-9]+' | head -1
}

build() {
    local name="$1"
    shift
    local log="$WORKDIR/build-$name.log"
    if ! g++ $FLAGS "$@" -o "$WORKDIR/$name" ./*.cpp -lpthread > "$log" 2>&1; then
        fail "no compila la variante $name"
        cat "$log"
        return 1
    fi
    if [ -s "$log" ]; then
        fail "la variante $name compila con avisos"
        cat "$log"
        return 1
    fi
    echo "compila sin avisos: $name"
}

check_fragmentation() {
    awk '
        function near(a, b, tolerance) { return (a - b <= tolerance) && (b - a <= tolerance) }
        /^ +fragmentación externa:/ {
            value = $3; sub(/%/, "", value); value += 0
            events++; sum += value
            if (value > peak) peak = value
            last = value
        }
        /^Fragmentación externa: final/ {
            final = $4; sub(/%/, "", final); final += 0
            average = $9; sub(/%/, "", average); average += 0
            maximum = $12; sub(/%/, "", maximum); maximum += 0
            seen = 1
        }
        END {
            if (!seen) exit 1
            if (events == 0) exit (final == 0 && average == 0 && maximum == 0) ? 0 : 1
            if (!near(maximum, peak, 0.051)) exit 1
            if (!near(average, sum / events, 0.06)) exit 1
            if (!near(final, last, 0.051)) exit 1
        }
    ' "$1"
}

check_output() {
    local out="$1"
    local blockKB used useful overhead internal created deleted present accesses
    blockKB=$(extract 'bloque: [0-9]+ KB' "$out")
    used=$(extract 'Utilización del disco: [0-9]+' "$out")
    useful=$(extract 'Datos útiles: [0-9]+' "$out")
    overhead=$(extract 'Punteros/índices: [0-9]+' "$out")
    internal=$(extract 'Fragmentación interna: [0-9]+' "$out")
    created=$(extract 'Archivos: [0-9]+ creados' "$out")
    deleted=$(extract '[0-9]+ eliminados' "$out")
    present=$(extract '[0-9]+ presentes' "$out")
    accesses=$(extract 'Accesos simulados: [0-9]+' "$out")

    if [ -z "$blockKB" ] || [ -z "$accesses" ] || [ -z "$present" ]; then
        echo "salida sin estadísticas completas"
        return 1
    fi
    if [ $((useful + overhead + internal)) -ne $((used * blockKB * 1024)) ]; then
        echo "datos + overhead + interna = $((useful + overhead + internal)) pero usados x bloque = $((used * blockKB * 1024))"
        return 1
    fi
    if [ "$present" -ne $((created - deleted)) ]; then
        echo "presentes $present != creados $created - eliminados $deleted"
        return 1
    fi
    if [ "$created" -ne "$(grep -c '\] CREA archivo' "$out")" ]; then
        echo "creados no coincide con los eventos CREA"
        return 1
    fi
    if [ "$deleted" -ne "$(grep -c '\] ELIMINA archivo' "$out")" ]; then
        echo "eliminados no coincide con los eventos ELIMINA"
        return 1
    fi
    if [ "$accesses" -ne "$(grep -c '\] ACCESO archivo' "$out")" ]; then
        echo "accesos no coincide con los eventos ACCESO"
        return 1
    fi
    if ! check_fragmentation "$out"; then
        echo "fragmentación final, promedio o máxima no coincide con las muestras"
        return 1
    fi
}

simulate() {
    local binary="$1" mechanism="$2" disk="$3" block="$4" minKB="$5" maxKB="$6" seed="$7" speed="$8"
    local out="$WORKDIR/$binary-$mechanism-$disk-$block-$seed.out"
    local err="$out.err"
    local code
    printf '%s\n%s\n%s\n%s\n%s\n' "$disk" "$block" "$mechanism" "$minKB" "$maxKB" |
        timeout 300 "$WORKDIR/$binary" --speed "$speed" --seed "$seed" > "$out" 2> "$err"
    code=$?
    runs=$((runs + 1))
    if [ "$code" -ne 0 ]; then
        fail "$binary $mechanism [$disk $block $minKB $maxKB seed=$seed] terminó con código $code"
        head -20 "$err"
        return
    fi
    if [ -s "$err" ]; then
        fail "$binary $mechanism [$disk $block $minKB $maxKB seed=$seed] escribió en stderr"
        head -20 "$err"
        return
    fi
    local problem
    if ! problem=$(check_output "$out"); then
        fail "$binary $mechanism [$disk $block $minKB $maxKB seed=$seed]: $problem"
    fi
}

expect_rejection() {
    local label="$1" input="$2"
    shift 2
    local code
    printf "$input" | timeout 60 "$WORKDIR/asan" "$@" > /dev/null 2> "$WORKDIR/rejection.err"
    code=$?
    runs=$((runs + 1))
    if [ "$code" -ne 1 ]; then
        fail "entrada inválida ($label) debía terminar con código 1 y terminó con $code"
    fi
}

build plain || exit 1
build tsan -fsanitize=thread || exit 1
build asan -fsanitize=address,undefined -fno-sanitize-recover=undefined || exit 1

for binary in plain tsan asan; do
    for mechanism in $MECHANISMS; do
        for config in "${CONFIGS[@]}"; do
            read -r disk block minKB maxKB seed speed <<< "$config"
            simulate "$binary" "$mechanism" "$disk" "$block" "$minKB" "$maxKB" "$seed" "$speed"
        done
    done
    echo "variante $binary: matriz completa"
done

expect_rejection "disco cero" '0\n'
expect_rejection "texto en vez de número" 'abc\n'
expect_rejection "bloque que no divide el disco" '1\n3\n'
expect_rejection "mecanismo inexistente" '2\n4\nfoo\n'
expect_rejection "máximo menor que mínimo" '2\n4\ncontigua\n100\n20\n'
expect_rejection "mínimo mayor que el disco" '1\n4\ncontigua\n2000\n'
expect_rejection "velocidad cero" '2\n4\ncontigua\n20\n100\n' --speed 0
expect_rejection "semilla inválida" '2\n4\ncontigua\n20\n100\n' --seed xyz
expect_rejection "opción desconocida" '2\n4\ncontigua\n20\n100\n' --foo
echo "validación de entrada: casos rechazados comprobados"

echo
echo "ejecuciones: $runs | fallas: $failures"
[ "$failures" -eq 0 ]
