#!/bin/zsh
# Build local replacement packs from a dreamcomp PNG dump. Never package the dump.
set -eu
root="${0:A:h:h}"
engine="${1:-$root/../Sonic-Shuffle/workspace/upscale/full}"
source_dir="${2:-$root/workspace/ru/dump}"
output="${3:-$root/workspace/hd}"
[[ -x "$engine/realesrgan-ncnn-vulkan" && -d "$engine/models" ]] || {
  echo "Pass the folder containing realesrgan-ncnn-vulkan and models as argument 1." >&2
  exit 1
}
[[ -d "$source_dir" ]] || { echo "Missing PNG dump: $source_dir" >&2; exit 1; }
for name in video anime plus; do
  case "$name" in
    video) model=realesr-animevideov3 ;;
    anime) model=realesrgan-x4plus-anime ;;
    plus) model=realesrgan-x4plus ;;
  esac
  mkdir -p "$output/$name"
  "$engine/realesrgan-ncnn-vulkan" -i "$source_dir" -o "$output/$name" -m "$engine/models" -n "$model" -s 4 -f png
  for texture in "$source_dir"/*.png; do
    [[ -s "$output/$name/${texture:t}" ]] || { echo "Missing output for $texture" >&2; exit 1; }
  done
done
