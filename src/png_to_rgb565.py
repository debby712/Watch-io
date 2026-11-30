import sys
from pathlib import Path
from PIL import Image

WIDTH = 240
HEIGHT = 280


def rgb888_to_rgb565(r: int, g: int, b: int) -> int:
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)


def convert_png_to_cpp(png_path: Path, out_cpp: Path, var_name: str = "pixelArtBg240x280") -> None:
    img = Image.open(png_path).convert("RGB")
    if img.size != (WIDTH, HEIGHT):
        # Pixel Art 縮放務必用 NEAREST，避免模糊與混色
        img = img.resize((WIDTH, HEIGHT), Image.Resampling.NEAREST)

    pixels = list(img.getdata())
    values = [f"0x{rgb888_to_rgb565(r, g, b):04X}" for (r, g, b) in pixels]

    lines = [
        "#include <stdint.h>",
        "",
        f"const uint16_t {var_name}[{WIDTH} * {HEIGHT}] = {{",
    ]
    for i in range(0, len(values), 12):
        chunk = ", ".join(values[i : i + 12])
        lines.append(f"    {chunk},")
    lines.append("};")
    lines.append("")

    out_cpp.parent.mkdir(parents=True, exist_ok=True)
    out_cpp.write_text("\n".join(lines), encoding="utf-8")
    print(f"已產生 {out_cpp}（{len(values)} 像素）")


if __name__ == "__main__":
    if len(sys.argv) < 2:
        # print("用法: python png_to_rgb565.py <輸入.png> [輸出.cpp]")
        sys.exit(1)
    src_png = Path(sys.argv[1])
    dst_cpp = Path(sys.argv[2]) if len(sys.argv) >= 3 else Path("pixel_bg.cpp")
    convert_png_to_cpp(src_png, dst_cpp)