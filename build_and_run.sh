set -e

DURATION=${1:-100}
ROOT="$(cd "$(dirname "$0")" && pwd)"

echo "═══════════════════════════════════════════════════"
echo "  Real-Time Scheduler — Build & Run"
echo "  Simulation: ${DURATION} ms"
echo "═══════════════════════════════════════════════════"

# ── 1. C++ Build ─────────────────────────────────────────────────────
echo ""
echo "▶ Building C++ scheduler …"
mkdir -p "${ROOT}/build"
cd "${ROOT}/build"
cmake .. -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_FLAGS="-O2" > /dev/null
make -j"$(nproc)"
echo "  ✔ Build success: build/rts_scheduler"

# ── 2. Run C++ simulator ─────────────────────────────────────────────
echo ""
echo "▶ Running scheduler simulation (${DURATION} ms) …"
mkdir -p "${ROOT}/data"
cd "${ROOT}/build"
./rts_scheduler "${DURATION}"

# ── 3. Python visualiser ─────────────────────────────────────────────
echo ""
echo "▶ Installing Python dependencies …"
pip install -q -r "${ROOT}/python/requirements.txt"

echo ""
echo "▶ Launching dashboard visualiser …"
python3 "${ROOT}/python/visualize.py"
