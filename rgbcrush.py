from PIL import Image
import sys

img = Image.open(sys.argv[1]).convert("RGB")
WIDTH, HEIGHT = img.size

data = img.tobytes()
output = []

for i in range(WIDTH * HEIGHT):
    r = data[i * 3]
    g = data[i * 3 + 1]
    b = data[i * 3 + 2]

    # scale to 3/3/2 bits, rounding to nearest
    r3 = (r * 7 + 127) // 255
    g3 = (g * 7 + 127) // 255
    b2 = (b * 3 + 127) // 255

    output.append(r3 | (g3 << 3) | (b2 << 6))

with open("out.h", "w") as f:
    f.write("#include <stdint.h>\n\n")
    f.write(f"const uint8_t image[{WIDTH * HEIGHT}] = {{\n")
    for row in range(0, len(output), 16):
        chunk = output[row:row + 16]
        f.write("    " + ", ".join(f"0x{v:02x}" for v in chunk) + ",\n")
    f.write("};\n")