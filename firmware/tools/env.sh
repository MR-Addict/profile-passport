# Source from bash. Standard activated ESP-IDF installations work as-is.
project_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
if [[ -z "${IDF_PATH:-}" && -d "$project_dir/.tools/esp-idf" ]]; then
  export IDF_PATH="$project_dir/.tools/esp-idf"
  export IDF_TOOLS_PATH="$project_dir/.tools/idf-tools"
  export IDF_PYTHON_ENV_PATH="$IDF_TOOLS_PATH/python_env/idf5.5_py3.12_env"
  export ESP_ROM_ELF_DIR="$IDF_TOOLS_PATH/tools/esp-rom-elfs/20241011"
  export PATH="$IDF_PYTHON_ENV_PATH/bin:$IDF_PATH/tools:$IDF_TOOLS_PATH/ninja/bin:$IDF_TOOLS_PATH/tools/riscv32-esp-elf/esp-14.2.0_20251107/riscv32-esp-elf/bin:$PATH"
  # This local clone only checks out submodules for the ESP32-C3 target.
  export IDF_SKIP_CHECK_SUBMODULES=1
fi
export ESP_IDF_VERSION="${ESP_IDF_VERSION:-5.5}"
