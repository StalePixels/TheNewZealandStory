# The programs that paint

They read the original in `original/`, and have none of its shapes. They need Pillow and NumPy. Each one also writes pictures to look at to `build/art/`.

| Program | What it paints | Then |
|---|---|---|
| `tiles.py [SET ...]` | the six sets of tiles, as they stand in the levels | `masks.py palette tilesN art/tilesN/set.png`, `masks.py make tilesN` |
| `things.py` | all that moves, and the bosses | `masks.py palette things art/things/s001.png`, `masks.py palette bossN art/bossN/s20.png`, `masks.py make` |
| `loading.py` | the loading screen | `masks.py palette loading art/loading/screen.png`, `masks.py make loading` |
| `ending.py` | the colours of the last picture, `data/ending.bin` | `scenery.py` |
| `scenery.py` | the sceneries, wholly ours, `data/scenery1.bin` to `data/scenery4.bin` | |

`masks.py` is `tools/masks.py`. `paint.py` is what the programs share. A colour in them is three digits from 0 to 7: red, green, blue.
