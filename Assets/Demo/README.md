# Demo catalog illustrations

The dress, coat, sneakers and wardrobe are original SVG drawings for Shuba. The matching 480 × 640 JPEG XL files are bundled with the app. A new debug catalog copies them to its private photo directory once. Existing catalogs and empty release catalogs get no sample media.

The cardigan and the second photo of the coat intentionally have missing media. They demonstrate recovery and fallback to a usable photo.

## Updating the images

Edit the SVG. Render it to an opaque 480 × 640 PNG using Inkscape. The bundled files were encoded from RGBA8 pixels with [Shuba’s JPEG XL codec](../../Source/Platform/JpegXlPhotoCodec.cpp) at quality 92 and effort 7. The optional libjxl command-line encoder can also create a replacement. For example, from this directory run

```sh
inkscape dress.svg --export-filename=dress.png
cjxl dress.png dress.jxl -q 92 -e 7
```

Only the SVG and JPEG XL belong in version control. The regular builds consume the checked-in JPEG XL files. After changing one, run the host `[demo]` test and regenerate the Android project. The test checks the actual decoder, stored dimensions, file lengths and second-launch behavior. Android validation compares each embedded payload with its source.
