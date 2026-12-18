"""Pack the user's staged WiiDS HUD lettering into one local 3DS atlas."""
import argparse
from pathlib import Path
import subprocess
import tempfile
from PIL import Image


def recolor(source, top, bottom):
    source = source.convert("RGBA")
    output = Image.new("RGBA", source.size)
    pixels = []
    for y in range(source.height):
        f = y / max(1, source.height - 1)
        light = [round(a + (b-a)*f) for a,b in zip(top,bottom)]
        for x in range(source.width):
            r,g,b,a = source.getpixel((x,y))
            pixels.append(tuple(round(12+(v-12)*r/255) for v in light)+(a,))
    output.putdata(pixels)
    return output


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("source", type=Path)
    cli.add_argument("destination", type=Path)
    cli.add_argument("--tex3ds", default="C:/devkitPro/tools/bin/tex3ds.exe")
    args = cli.parse_args()
    args.destination.mkdir(parents=True, exist_ok=True)
    keys = list("0123456789abcdefghijklmnopqrstuvwxyz") + ["colon","period","slash","dash"]
    palettes = [((242,239,230),(242,239,230)),((255,246,200),(216,184,88)),
                ((212,245,122),(76,184,60))]
    atlas = Image.new("RGBA",(512,256))
    for palette,(top,bottom) in enumerate(palettes):
        for index,key in enumerate(keys):
            image = recolor(Image.open(args.source/f"duo_hud_glyph_{key}.png"),top,bottom)
            cell=palette*40+index
            atlas.paste(image.resize((32,32)),((cell%16)*32,(cell//16)*32))
    with tempfile.TemporaryDirectory(dir=args.destination) as temp:
        png=Path(temp)/"letters.png"
        atlas.save(png)
        subprocess.run([args.tex3ds,"-f","rgba8888","-o",str(args.destination/"duo_letters.t3x"),str(png)],check=True)


if __name__=="__main__":
    main()
